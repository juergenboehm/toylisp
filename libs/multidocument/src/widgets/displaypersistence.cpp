#include "multidocumenteditor_p.h"

#include "multidocument/imageview.h"
#include "multidocument/overallview.h"
#include "objectview_p.h"
#include <QComboBox>
#include <QMap>
#include <QPlainTextEdit>
#include <QScopedValueRollback>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTreeWidget>

namespace multidocument {
using namespace detail;

void MultiDocumentEditor::advanceDisplayTarget()
{
    ++d->displayRestoreGeneration;
    if (!d->restoringDisplay && !d->loading)
        d->pendingActiveDisplay.reset();
}

void MultiDocumentEditor::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    restoreSavedDisplayState();
}

bool MultiDocumentEditor::compatibleDisplayState(const DisplayPageState &state) const
{
    if (state.kind == DisplayKind::Files && state.objectId.isEmpty())
        return true;
    const auto metadata = navigationObject(state.objectId);
    if (!metadata || metadata->type != state.type)
        return false;
    switch (state.kind) {
    case DisplayKind::Files:
        return true;
    case DisplayKind::Editor:
        return isTextObject(metadata->type);
    case DisplayKind::Overall:
        return state.objectId == d->session.manifest().mainObjectId
               && (state.type == ObjectType::Text || state.type == ObjectType::Html);
    case DisplayKind::Content:
        return state.type == ObjectType::Text || state.type == ObjectType::Html;
    case DisplayKind::Image:
        return state.type == ObjectType::Image;
    }
    return false;
}

DisplayPageState MultiDocumentEditor::pageState(
    QWidget &page, DisplayKind kind, const QString &id) const
{
    DisplayPageState state;
    state.kind = kind;
    state.objectId = id;
    if (const auto metadata = navigationObject(id))
        state.type = metadata->type;
    state.position = capturePosition(&page);
    if (auto *editor = qobject_cast<QPlainTextEdit *>(&page))
        state.wrap = editor->lineWrapMode() == QPlainTextEdit::WidgetWidth;
    return state;
}

DisplayState MultiDocumentEditor::captureDisplayState() const
{
    DisplayState result;
    if (d->pendingActiveDisplay) {
        result.pages = d->pendingDisplayPages;
        for (int i = 0; i < result.pages.size(); ++i) {
            if (result.pages[i].key() == d->pendingActiveDisplay->key())
                result.active = i;
        }
        return result;
    }
    QMap<QString, DisplayPageState> records;
    for (const auto &state : d->pendingDisplayPages) {
        if (compatibleDisplayState(state))
            records.insert(state.key(), state);
    }
    auto filesState = pageState(*d->filePage, DisplayKind::Files, selectedObjectId());
    if (d->pages->currentWidget() == d->filePage || !records.contains(filesState.key()))
        records.insert(filesState.key(), filesState);
    QString activeKey = filesState.key();
    const auto manifest = d->session.manifest();
    for (const auto &metadata : manifest.objects) {
        const auto content = d->session.objectSession(metadata.id);
        auto view = content ? d->views.value(content.get()) : nullptr;
        if (!view || !view->widget() || !content->isActive())
            continue;
        auto state = pageState(
            *view->widget(),
            view->textEditor() ? DisplayKind::Editor : DisplayKind::Image,
            metadata.id);
        records.insert(state.key(), state);
        if (d->pages->currentWidget() == view->widget())
            activeKey = state.key();
    }
    if (d->overallView) {
        auto state = pageState(*d->overallView, DisplayKind::Overall, manifest.mainObjectId);
        if (d->overallView->displayedObjectId() != manifest.mainObjectId)
            state.position.valid = false;
        if (compatibleDisplayState(state)) {
            records.insert(state.key(), state);
            if (d->pages->currentWidget() == d->overallView)
                activeKey = state.key();
        }
    }
    for (auto it = d->contentViews.cbegin(); it != d->contentViews.cend(); ++it) {
        auto state = pageState(*it.value(), DisplayKind::Content, it.key());
        if (!compatibleDisplayState(state))
            continue;
        records.insert(state.key(), state);
        if (d->pages->currentWidget() == it.value())
            activeKey = state.key();
    }
    for (auto it = records.cbegin(); it != records.cend(); ++it) {
        if (it.key() == activeKey)
            result.active = result.pages.size();
        result.pages.append(it.value());
    }
    return result;
}

void MultiDocumentEditor::saveDisplayState()
{
    if (d->session.filePath().isEmpty() || !d->localStateStorage)
        return;
    QString error;
    if (!DisplayStateStore::save(
            d->session.filePath(),
            d->session.manifest().documentId,
            captureDisplayState(),
            error,
            *d->localStateStorage))
        emit diagnostic(
            tr("Cannot save local display state — %1: %2").arg(d->session.filePath(), error));
}

void MultiDocumentEditor::applyPageState(QWidget &page, const DisplayPageState &state, bool position)
{
    auto saved = state.position;
    if (auto *editor = qobject_cast<QPlainTextEdit *>(&page)) {
        if (auto *adapter = editorAdapter(editor))
            adapter->setTextPointSize(saved.font.pointSizeF());
        editor->setLineWrapMode(state.wrap ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    } else if (auto *view = qobject_cast<OverallView *>(&page)) {
        auto font = view->browser()->font();
        font.setPointSizeF(saved.font.pointSizeF());
        view->browser()->setFont(font);
        saved.font = font;
    }
    if (position)
        restorePosition(saved, &page);
}

void MultiDocumentEditor::restorePagePosition(QWidget &page, const DisplayPageState &state)
{
    applyPageState(page, state, true);
    const auto expected = capturePosition(&page);
    const auto generation = d->displayRestoreGeneration;
    const auto revision = d->session.revision();
    const QPointer<QWidget> target(&page);
    // First-show geometry can settle after the initial application. Do not let
    // that final scroll adjustment retarget a user's later page, cursor or zoom.
    for (auto *bar : page.findChildren<QScrollBar *>()) {
        connect(bar, &QScrollBar::actionTriggered, this, [this] { ++d->displayRestoreGeneration; });
        connect(bar, &QScrollBar::sliderPressed, this, [this] { ++d->displayRestoreGeneration; });
    }
    QTimer::singleShot(0, this, [this, target, state, generation, revision, expected] {
        if (!target || d->pages->currentWidget() != target
            || generation != d->displayRestoreGeneration || revision != d->session.revision())
            return;
        const auto current = capturePosition(target);
        if (current.cursor != expected.cursor || current.anchor != expected.anchor
            || current.font.pointSizeF() != expected.font.pointSizeF())
            return;
        if (auto *editor = qobject_cast<QPlainTextEdit *>(target.data())) {
            if ((editor->lineWrapMode() == QPlainTextEdit::WidgetWidth) != state.wrap)
                return;
        }
        applyPageState(*target, state, true);
    });
}

void MultiDocumentEditor::restorePendingPage(
    QWidget &page, DisplayKind kind, const QString &id, bool position)
{
    DisplayPageState key;
    key.kind = kind;
    key.objectId = id;
    for (int i = 0; i < d->pendingDisplayPages.size(); ++i) {
        if (d->pendingDisplayPages[i].key() != key.key())
            continue;
        const auto state = d->pendingDisplayPages.takeAt(i);
        if (!compatibleDisplayState(state))
            return;
        if (position)
            restorePagePosition(page, state);
        else
            applyPageState(page, state, false);
        return;
    }
}

void MultiDocumentEditor::restoreSavedDisplayState()
{
    if (!d->pendingActiveDisplay || d->restoringDisplay)
        return;
    const auto state = *d->pendingActiveDisplay;
    d->pendingActiveDisplay.reset();
    QScopedValueRollback<bool> guard(d->restoringDisplay, true);
    if (!compatibleDisplayState(state)) {
        showFiles();
        return;
    }
    QString error;
    if (state.kind == DisplayKind::Editor || state.kind == DisplayKind::Image) {
        if (!openObject(state.objectId, error))
            emit diagnostic(error);
    } else if (state.kind == DisplayKind::Overall) {
        showOverallView();
        if (d->overallView->isStale())
            showFiles();
    } else if (state.kind == DisplayKind::Content) {
        const auto metadata = navigationObject(state.objectId);
        const NavigationTarget target{NavigationKind::Content, state.objectId, metadata->path, {}};
        if (visit(target, error)) {
            restorePagePosition(*d->pages->currentWidget(), state);
            recordVisit(target);
        } else {
            showFiles();
            emit diagnostic(error);
        }
    } else {
        showFiles();
        {
            const QSignalBlocker blocker(d->objects);
            d->objects->setCurrentIndex(d->objects->findData(state.objectId));
        }
        selectObject(state.objectId);
        restorePendingPage(*d->filePage, DisplayKind::Files, state.objectId);
        updateActions();
    }
}

} // namespace multidocument
