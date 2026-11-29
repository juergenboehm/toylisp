#pragma once

#include "multidocument/render/composer.h"
#include <QTimer>
#include <QWidget>

class QLabel;
class QTextBrowser;

namespace multidocument {
class MultiDocumentSession;
}

// Owns only derived documents. Sources, histories and jobs stay in the session.
class OverallView : public QWidget
{
    Q_OBJECT

public:
    explicit OverallView(multidocument::MultiDocumentSession &session, QWidget *parent = nullptr);

    ~OverallView() override;

    QTextBrowser *browser() const;

    bool isStale() const;

    bool hasSuccessfulBuild() const;

    quint64 publishedRevision() const;

    QString errorMessage() const;

    void ensureCurrent();

    void refresh();

    void reset();

signals:
    void diagnostic(const QString &message);

    void buildStarted(quint64 revision);

    void buildFinished(quint64 revision, bool published);

protected:
    void showEvent(QShowEvent *event) override;

    void hideEvent(QHideEvent *event) override;

private:
    void invalidate();

    void schedule();

    void rebuild(bool force);

    void publish(std::unique_ptr<multidocument::render::RenderCandidate> next, const QString &mainId);

    void updateStatus();

    multidocument::MultiDocumentSession &session;
    QTextBrowser *textBrowser;
    QLabel *status;
    QTimer timer;
    std::unique_ptr<multidocument::render::RenderCandidate> candidate;
    QString targetId;
    QString failure;
    quint64 renderedRevision = 0;
    bool stale = true;
    bool building = false;
    bool refreshAgain = false;
};
