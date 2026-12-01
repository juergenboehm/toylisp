#include "multidocument/overallview.h"

#include "multidocument/multidocumentsession.h"
#include <QHideEvent>
#include <QLabel>
#include <QScrollBar>
#include <QShowEvent>
#include <QTextBlock>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace multidocument {

using namespace multidocument::render;

OverallView::OverallView(
    MultiDocumentSession &session,
    std::shared_ptr<const Renderer> renderer,
    QWidget *parent,
    const QString &objectId,
    const std::optional<QFont> &font)
    : QWidget(parent)
    , session(session)
    , renderer(std::move(renderer))
    , requestedObjectId(objectId)
{
    setObjectName(objectId.isEmpty() ? "multiDocumentOverallView" : "multiDocumentContentView");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    status = new QLabel(this);
    status->setObjectName("multiDocumentViewStatus");
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);

    textBrowser = new QTextBrowser(this);
    textBrowser->setObjectName("multiDocumentBrowser");
    if (font)
        textBrowser->setFont(*font);
    textBrowser->setOpenLinks(false);
    textBrowser->setOpenExternalLinks(false);
    connect(textBrowser, &QTextBrowser::anchorClicked, this, &OverallView::linkActivated);
    layout->addWidget(textBrowser);
    setFocusProxy(textBrowser);

    timer.setSingleShot(true);
    timer.setInterval(150);
    connect(&timer, &QTimer::timeout, this, &OverallView::ensureCurrent);
    connect(&session, &MultiDocumentSession::contentsChanged, this, &OverallView::invalidate);
    updateStatus();
}

OverallView::~OverallView()
{
    // Detach before the unique candidate/document is destroyed. QTextBrowser
    // must never take ownership of the source or of our retained candidate.
    textBrowser->setDocument(nullptr);
}

QTextBrowser *OverallView::browser() const
{
    return textBrowser;
}

bool OverallView::isStale() const
{
    return stale;
}

bool OverallView::hasSuccessfulBuild() const
{
    return bool(candidate);
}

quint64 OverallView::publishedRevision() const
{
    return renderedRevision;
}

QString OverallView::errorMessage() const
{
    return failure;
}

QString OverallView::displayedObjectId() const
{
    return targetId;
}

bool OverallView::prepare()
{
    rebuild(false);
    return !stale && bool(candidate);
}

bool OverallView::hasAnchor(const QString &name) const
{
    if (!candidate)
        return false;
    for (auto block = candidate->document()->begin(); block.isValid(); block = block.next()) {
        if (block.charFormat().anchorNames().contains(name))
            return true;
        for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment) {
            if (fragment.fragment().charFormat().anchorNames().contains(name))
                return true;
        }
    }
    return false;
}

bool OverallView::containsObject(const QString &objectId) const
{
    if (!candidate)
        return false;
    if (targetId == objectId)
        return true;
    for (const auto &reference : candidate->references()) {
        if (reference.kind == ReferenceKind::Include && reference.objectId == objectId)
            return true;
    }
    return false;
}

bool OverallView::findLink(const QUrl &url, PackageReference &reference) const
{
    if (candidate) {
        for (const auto &entry : candidate->references()) {
            if (entry.kind == ReferenceKind::Link && entry.url == url) {
                reference = entry;
                return true;
            }
        }
    }
    return false;
}

void OverallView::ensureCurrent()
{
    if (isVisible())
        rebuild(false);
}

void OverallView::refresh()
{
    rebuild(true);
}

void OverallView::reset()
{
    timer.stop();
    textBrowser->setDocument(nullptr);
    candidate.reset();
    targetId.clear();
    failure.clear();
    renderedRevision = 0;
    stale = true;
    updateStatus();
}

void OverallView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    ensureCurrent();
}

void OverallView::hideEvent(QHideEvent *event)
{
    timer.stop();
    QWidget::hideEvent(event);
}

void OverallView::invalidate()
{
    stale = true;
    updateStatus();
    schedule();
}

void OverallView::schedule()
{
    if (isVisible())
        timer.start();
}

void OverallView::rebuild(bool force)
{
    if (building) {
        refreshAgain |= force;
        return;
    }
    if (!force && !stale)
        return;
    timer.stop();
    building = true;
    const auto revision = session.revision();
    MultiDocument snapshot;
    QString snapshotError;
    Diagnostic error;
    std::unique_ptr<RenderResult> next;
    bool ok = session.snapshot(snapshot, snapshotError);
    emit buildStarted(revision);
    if (ok) {
        ok = renderer && renderer->render({snapshot, requestedObjectId}, next, error);
        if (!renderer)
            error.message = tr("No renderer is configured.");
    } else
        error.message = snapshotError;

    const bool current = revision == session.revision();
    if (!current) {
        stale = true;
        schedule();
    } else if (ok) {
        publish(
            std::move(next),
            requestedObjectId.isEmpty() ? snapshot.mainObjectId() : requestedObjectId);
        renderedRevision = revision;
        failure.clear();
        stale = false;
    } else {
        stale = true;
        failure = error.toString();
        emit diagnostic(
            tr("View build failed — %1: %2")
                .arg(
                    session.filePath().isEmpty() ? tr("Unsaved MultiDocument") : session.filePath(),
                    failure));
    }
    building = false;
    updateStatus();
    emit buildFinished(revision, current && ok);
    if (refreshAgain) {
        refreshAgain = false;
        QTimer::singleShot(0, this, &OverallView::refresh);
    }
}

void OverallView::publish(std::unique_ptr<RenderResult> next, const QString &mainId)
{
    const bool preserve = candidate && mainId == targetId;
    const auto selection = textBrowser->textCursor();
    const int position = selection.position();
    const int anchor = selection.anchor();
    const auto top = textBrowser->cursorForPosition(QPoint(0, 0));
    const int topPosition = top.position();
    const int topY = textBrowser->cursorRect(top).top();
    const int horizontal = textBrowser->horizontalScrollBar()->value();
    next->document()->setDefaultFont(textBrowser->font());
    textBrowser->setDocument(next->document());
    candidate = std::move(next);
    targetId = mainId;
    if (preserve) {
        const int end = textBrowser->document()->characterCount() - 1;
        QTextCursor cursor(textBrowser->document());
        cursor.setPosition(qMin(anchor, end));
        cursor.setPosition(qMin(position, end), QTextCursor::KeepAnchor);
        textBrowser->setTextCursor(cursor);
        cursor.setPosition(qMin(topPosition, end));
        auto *vertical = textBrowser->verticalScrollBar();
        vertical->setValue(vertical->value() + textBrowser->cursorRect(cursor).top() - topY);
        textBrowser->horizontalScrollBar()->setValue(horizontal);
    }
}

void OverallView::updateStatus()
{
    if (!failure.isEmpty())
        status->setText(
            candidate ? tr("View out of date — last refresh failed: %1").arg(failure)
                      : tr("Cannot build the overall view: %1").arg(failure));
    else if (stale)
        status->setText(
            candidate ? tr("View out of date — refresh pending.")
                      : tr("No overall view built yet."));
    else
        status->setText(requestedObjectId.isEmpty() ? tr("Overall view") : tr("Content view"));
}

} // namespace multidocument
