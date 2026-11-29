#include "overallview.h"

#include "multidocument/multidocumentsession.h"
#include <QHideEvent>
#include <QLabel>
#include <QScrollBar>
#include <QShowEvent>
#include <QTextBrowser>
#include <QVBoxLayout>

using namespace multidocument;
using namespace multidocument::render;

OverallView::OverallView(MultiDocumentSession &session, QWidget *parent)
    : QWidget(parent)
    , session(session)
{
    setObjectName("multiDocumentOverallView");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    status = new QLabel(this);
    status->setObjectName("multiDocumentViewStatus");
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);

    textBrowser = new QTextBrowser(this);
    textBrowser->setObjectName("multiDocumentBrowser");
    textBrowser->setFont(QFont("DejaVu Sans", 12));
    textBrowser->setOpenLinks(false);
    textBrowser->setOpenExternalLinks(false);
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
    std::unique_ptr<RenderCandidate> next;
    bool ok = session.snapshot(snapshot, snapshotError);
    emit buildStarted(revision);
    if (ok)
        ok = Composer::compose(snapshot, next, error);
    else
        error.message = snapshotError;

    const bool current = revision == session.revision();
    if (!current) {
        stale = true;
        schedule();
    } else if (ok) {
        publish(std::move(next), snapshot.mainObjectId());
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

void OverallView::publish(std::unique_ptr<RenderCandidate> next, const QString &mainId)
{
    const bool preserve = candidate && mainId == targetId;
    const auto selection = textBrowser->textCursor();
    const int position = selection.position();
    const int anchor = selection.anchor();
    const auto top = textBrowser->cursorForPosition(QPoint(0, 0));
    const int topPosition = top.position();
    const int topY = textBrowser->cursorRect(top).top();
    const int horizontal = textBrowser->horizontalScrollBar()->value();
    next->document->setDefaultFont(textBrowser->font());
    textBrowser->setDocument(next->document.get());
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
        status->setText(tr("Overall view"));
}
