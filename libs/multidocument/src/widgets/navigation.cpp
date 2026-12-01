#include "multidocumenteditor_p.h"

#include "multidocument/imageview.h"
#include "multidocument/overallview.h"
#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QComboBox>
#include <QDesktopServices>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextLayout>
#include <QTreeWidget>

namespace multidocument {
using namespace detail;
using namespace multidocument::render;

std::optional<ObjectMetadata> MultiDocumentEditor::navigationObject(const QString &id) const
{
    for (const auto &metadata : d->session.manifest().objects) {
        if (metadata.id == id)
            return metadata;
    }
    return {};
}

bool MultiDocumentEditor::canNavigateBack() const
{
    return d->navigationIndex > 0;
}

bool MultiDocumentEditor::canNavigateForward() const
{
    return d->navigationIndex >= 0 && d->navigationIndex + 1 < d->navigationHistory.size();
}

void MultiDocumentEditor::navigateBack()
{
    if (canNavigateBack())
        moveHistory(-1);
}

void MultiDocumentEditor::navigateForward()
{
    if (canNavigateForward())
        moveHistory(1);
}

void MultiDocumentEditor::moveHistory(int step)
{
    const int next = d->navigationIndex + step;
    // visit() may update the current position, so keep this destination by value.
    const auto entry = d->navigationHistory.at(next);
    QString error;
    if (!visit(entry.target, error, &entry.position)) {
        reportNavigationError(error);
        return;
    }
    d->navigationIndex = next;
    emit navigationChanged();
}

void MultiDocumentEditor::setExternalUrlOpener(ExternalUrlOpener opener)
{
    d->externalUrlOpener = opener ? std::move(opener)
                                  : ExternalUrlOpener(QDesktopServices::openUrl);
}

void MultiDocumentEditor::reportNavigationError(const QString &error)
{
    emit diagnostic(tr("Navigation failed — %1: %2")
                        .arg(
                            d->session.filePath().isEmpty() ? tr("Unsaved MultiDocument")
                                                            : d->session.filePath(),
                            error));
}

void MultiDocumentEditor::connectView(OverallView &view)
{
    connect(&view, &OverallView::diagnostic, this, &MultiDocumentEditor::diagnostic);
    connect(&view, &OverallView::buildFinished, this, [this, source = &view](quint64, bool published) {
        if (published && source == d->overallView && d->pages->currentWidget() == source
            && d->navigationIndex < 0)
            recordVisit(targetFor(*source));
        updateActions();
    });
    connect(&view, &OverallView::linkActivated, this, [this, source = &view](const QUrl &url) {
        if (d->pages->currentWidget() != source)
            return;
        QString error;
        if (!followLink(url, error))
            reportNavigationError(error);
    });
}

OverallView *MultiDocumentEditor::contentView(const QString &objectId)
{
    auto *view = d->contentViews.value(objectId);
    if (!view) {
        view = new OverallView(d->session, d->renderer, d->pages, objectId, d->viewFont);
        d->pages->addWidget(view);
        d->contentViews.insert(objectId, view);
        connectView(*view);
    }
    return view;
}

void MultiDocumentEditor::clearNavigation()
{
    d->pages->setCurrentWidget(d->filePage);
    d->navigationHistory.clear();
    d->navigationIndex = -1;
    qDeleteAll(d->contentViews);
    d->contentViews.clear();
    emit navigationChanged();
}

NavigationTarget MultiDocumentEditor::targetFor(const OverallView &view) const
{
    return {
        &view == d->overallView ? NavigationKind::Overall : NavigationKind::Content,
        view.displayedObjectId(),
        view.browser()->document()->baseUrl().path(QUrl::FullyDecoded).mid(1),
        {}};
}

bool MultiDocumentEditor::displays(const NavigationTarget &target) const
{
    const auto metadata = navigationObject(target.objectId);
    if (!metadata || metadata->path != target.path)
        return false;
    if (auto *view = qobject_cast<OverallView *>(d->pages->currentWidget()))
        return view->displayedObjectId() == target.objectId;
    if (qobject_cast<ImageView *>(d->pages->currentWidget()))
        return target.kind == NavigationKind::Image && d->openedObjectId == target.objectId;
    return d->pages->currentWidget() == d->filePage && target.kind == NavigationKind::Files
           && selectedObjectId() == target.objectId;
}

NavigationPosition MultiDocumentEditor::capturePosition(QWidget *page) const
{
    if (!page)
        page = d->pages->currentWidget();
    NavigationPosition result;
    result.valid = true;
    if (auto *editor = qobject_cast<QPlainTextEdit *>(page)) {
        result.cursor = editor->textCursor().position();
        result.anchor = editor->textCursor().anchor();
        const auto top = editor->cursorForPosition(QPoint(0, 0));
        result.top = top.position();
        result.topOffset = editor->cursorRect(top).top();
        result.font = editor->font();
        result.scroll
            = {editor->horizontalScrollBar()->value(), editor->verticalScrollBar()->value()};
    } else if (auto *view = qobject_cast<OverallView *>(page)) {
        auto *browser = view->browser();
        const auto cursor = browser->textCursor();
        const auto top = browser->cursorForPosition(QPoint(0, 0));
        result.cursor = cursor.position();
        result.anchor = cursor.anchor();
        result.top = top.position();
        result.topOffset = browser->cursorRect(top).top();
        result.font = browser->font();
        result.scroll
            = {browser->horizontalScrollBar()->value(), browser->verticalScrollBar()->value()};
    } else if (auto *image = qobject_cast<ImageView *>(page)) {
        auto *area = image->findChild<QScrollArea *>();
        result.scroll = {area->horizontalScrollBar()->value(), area->verticalScrollBar()->value()};
    } else if (page == d->filePage)
        result.scroll
            = {d->files->horizontalScrollBar()->value(), d->files->verticalScrollBar()->value()};
    else
        result.valid = false;
    return result;
}

void MultiDocumentEditor::restorePosition(const NavigationPosition &position, QWidget *page)
{
    if (!page)
        page = d->pages->currentWidget();
    if (!position.valid)
        return;
    if (auto *editor = qobject_cast<QPlainTextEdit *>(page)) {
        if (auto *adapter = editorAdapter(editor))
            adapter->setTextPointSize(position.font.pointSizeF());
        const int end = editor->document()->characterCount() - 1;
        QTextCursor cursor(editor->document());
        cursor.setPosition(qBound(0, position.anchor, end));
        cursor.setPosition(qBound(0, position.cursor, end), QTextCursor::KeepAnchor);
        editor->setTextCursor(cursor);
        // QPlainTextEdit lays out wrapped blocks lazily. Its scrollbar value
        // counts visual lines whose preceding estimates can change on reopen.
        // Resolve the saved text position to a visual line in the new layout.
        cursor.setPosition(qBound(0, position.top, end));
        const auto block = cursor.block();
        editor->document()->documentLayout()->blockBoundingRect(block);
        const auto line = block.layout()->lineForTextPosition(cursor.positionInBlock());
        editor->verticalScrollBar()->setValue(
            block.firstLineNumber() + (line.isValid() ? line.lineNumber() : 0));
        editor->horizontalScrollBar()->setValue(position.scroll.x());
    } else if (auto *view = qobject_cast<OverallView *>(page)) {
        auto *browser = view->browser();
        browser->setFont(position.font);
        const int end = browser->document()->characterCount() - 1;
        QTextCursor cursor(browser->document());
        cursor.setPosition(qBound(0, position.anchor, end));
        cursor.setPosition(qBound(0, position.cursor, end), QTextCursor::KeepAnchor);
        browser->setTextCursor(cursor);
        cursor.setPosition(qBound(0, position.top, end));
        auto *vertical = browser->verticalScrollBar();
        vertical->setValue(
            vertical->value() + browser->cursorRect(cursor).top() - position.topOffset);
        browser->horizontalScrollBar()->setValue(position.scroll.x());
    } else if (auto *image = qobject_cast<ImageView *>(page)) {
        auto *area = image->findChild<QScrollArea *>();
        area->horizontalScrollBar()->setValue(position.scroll.x());
        area->verticalScrollBar()->setValue(position.scroll.y());
    } else if (page == d->filePage) {
        d->files->horizontalScrollBar()->setValue(position.scroll.x());
        d->files->verticalScrollBar()->setValue(position.scroll.y());
    }
}

void MultiDocumentEditor::rememberPosition()
{
    if (d->navigationIndex < 0)
        return;
    auto &entry = d->navigationHistory[d->navigationIndex];
    // Changing the selected main object is a file action, not a link visit.
    if (d->pages->currentWidget() == d->overallView && entry.target.kind == NavigationKind::Overall
        && d->overallView->hasSuccessfulBuild()) {
        const auto actual = targetFor(*d->overallView);
        if (actual.objectId != entry.target.objectId)
            entry.target = actual;
    }
    if (displays(entry.target))
        entry.position = capturePosition();
}

void MultiDocumentEditor::recordVisit(const NavigationTarget &target, bool branch)
{
    if (d->navigationIndex < 0 || !(d->navigationHistory[d->navigationIndex].target == target)) {
        d->navigationHistory.resize(d->navigationIndex + 1);
        d->navigationHistory.append({target, capturePosition()});
        ++d->navigationIndex;
    } else {
        if (branch)
            d->navigationHistory.resize(d->navigationIndex + 1);
        d->navigationHistory[d->navigationIndex].position = capturePosition();
    }
    emit navigationChanged();
}

bool MultiDocumentEditor::visit(
    const NavigationTarget &target, QString &error, const NavigationPosition *position)
{
    advanceDisplayTarget();
    error.clear();
    const auto metadata = navigationObject(target.objectId);
    if (!metadata || metadata->path != target.path) {
        error = tr("The navigation target no longer exists or was renamed: %1").arg(target.path);
        return false;
    }
    if (target.kind == NavigationKind::Content || target.kind == NavigationKind::Overall) {
        if (metadata->type != ObjectType::Text && metadata->type != ObjectType::Html) {
            error
                = tr("The navigation target is no longer a text/HTML document: %1").arg(target.path);
            return false;
        }
        auto *view = target.kind == NavigationKind::Overall
                             && target.objectId == d->session.manifest().mainObjectId
                         ? ensureOverallView()
                         : contentView(target.objectId);
        if (!view->prepare()) {
            error = view->errorMessage();
            if (error.isEmpty())
                error = tr("The target changed during composition; please try again.");
            return false;
        }
        if (!target.fragment.isEmpty() && !view->hasAnchor(target.fragment)) {
            error = tr("Anchor \"%1\" was not found in %2.").arg(target.fragment, target.path);
            return false;
        }
        rememberPosition();
        d->viewingObject = false;
        d->pages->setCurrentWidget(view);
        d->filesAction->setChecked(false);
        restorePendingPage(
            *view,
            view == d->overallView ? DisplayKind::Overall : DisplayKind::Content,
            target.objectId,
            false);
        if (position && position->valid)
            restorePosition(*position);
        else if (!target.fragment.isEmpty())
            view->browser()->scrollToAnchor(target.fragment);
        else {
            view->browser()->moveCursor(QTextCursor::Start);
            view->browser()->verticalScrollBar()->setValue(0);
            view->browser()->horizontalScrollBar()->setValue(0);
        }
        view->setFocus();
    } else if (target.kind == NavigationKind::Image) {
        if (metadata->type != ObjectType::Image) {
            error = tr("The navigation target is no longer an image: %1").arg(target.path);
            return false;
        }
        rememberPosition();
        if (!activateObject(target.objectId, error, true))
            return false;
        if (position)
            restorePosition(*position);
    } else {
        if (metadata->type == ObjectType::Image || metadata->type == ObjectType::Text
            || metadata->type == ObjectType::Html) {
            error = tr("The navigation target changed its file type: %1").arg(target.path);
            return false;
        }
        rememberPosition();
        showFiles();
        if (position)
            restorePosition(*position);
        d->files->setFocus();
    }
    {
        const QSignalBlocker blocker(d->objects);
        d->objects->setCurrentIndex(d->objects->findData(target.objectId));
    }
    selectObject(target.objectId);
    if (target.kind == NavigationKind::Files && position)
        restorePosition(*position);
    updateActions();
    emit activeEditorChanged();
    return true;
}

bool MultiDocumentEditor::followLink(const QUrl &url, QString &error)
{
    error.clear();
    auto *origin = qobject_cast<OverallView *>(d->pages->currentWidget());
    PackageReference reference;
    if (!origin || !origin->findLink(url, reference)) {
        error = tr("The link is not part of the displayed document: %1").arg(url.toString());
        return false;
    }
    const auto scheme = url.scheme().toLower();
    if (url.isValid() && (scheme == "https" || scheme == "http" || scheme == "mailto")) {
        if (!d->externalUrlOpener(url)) {
            error = tr("Cannot open external link: %1").arg(url.toString());
            return false;
        }
        return true;
    }
    if (scheme != "multidocument" || url.host() != d->session.manifest().documentId
        || !url.userInfo().isEmpty() || url.port() != -1 || url.hasQuery()) {
        error = tr("Invalid package navigation URL: %1").arg(url.toString());
        return false;
    }
    const auto metadata = navigationObject(reference.objectId);
    if (!metadata || metadata->path != reference.path) {
        error = tr("The linked file no longer exists or was renamed: %1").arg(reference.path);
        return false;
    }
    NavigationTarget target{
        NavigationKind::Files, metadata->id, metadata->path, url.fragment(QUrl::FullyDecoded)};
    if (metadata->type == ObjectType::Text || metadata->type == ObjectType::Html) {
        if (origin->containsObject(metadata->id)
            && (target.fragment.isEmpty() ? origin->displayedObjectId() == metadata->id
                                          : origin->hasAnchor(target.fragment))) {
            const auto fragment = target.fragment;
            target = targetFor(*origin);
            target.fragment = fragment;
        } else
            target.kind = metadata->id == d->session.manifest().mainObjectId
                              ? NavigationKind::Overall
                              : NavigationKind::Content;
    } else if (metadata->type == ObjectType::Image)
        target.kind = NavigationKind::Image;
    if (!visit(target, error))
        return false;
    recordVisit(target, true);
    return true;
}

void MultiDocumentEditor::showMainDocument()
{
    const auto metadata = navigationObject(d->session.manifest().mainObjectId);
    if (!metadata) {
        reportNavigationError(tr("No main document is selected."));
        return;
    }
    const NavigationTarget target{NavigationKind::Overall, metadata->id, metadata->path, {}};
    QString error;
    if (!visit(target, error))
        reportNavigationError(error);
    else
        recordVisit(target);
}

void MultiDocumentEditor::editViewObject()
{
    auto *view = qobject_cast<OverallView *>(d->pages->currentWidget());
    const auto id = view ? view->displayedObjectId() : selectedObjectId();
    QString error;
    if (!openObject(id, error))
        reportNavigationError(error);
}

} // namespace multidocument
