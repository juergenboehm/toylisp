#pragma once

#include "multidocument/widgets_export.h"

#include "multidocument/renderer.h"
#include <optional>
#include <QFont>
#include <QTimer>
#include <QWidget>

class QLabel;
class QTextBrowser;

namespace multidocument {
class MultiDocumentSession;
}

namespace multidocument {

// Owns only derived documents. Sources, histories and jobs stay in the session.
class MULTIDOCUMENT_WIDGETS_EXPORT OverallView : public QWidget
{
    Q_OBJECT

public:
    explicit OverallView(
        multidocument::MultiDocumentSession &session,
        std::shared_ptr<const multidocument::render::Renderer> renderer,
        QWidget *parent = nullptr,
        const QString &objectId = {},
        const std::optional<QFont> &font = {});

    ~OverallView() override;

    QTextBrowser *browser() const;

    bool isStale() const;

    bool hasSuccessfulBuild() const;

    quint64 publishedRevision() const;

    QString errorMessage() const;

    QString displayedObjectId() const;

    bool prepare();

    bool hasAnchor(const QString &name) const;

    bool containsObject(const QString &objectId) const;

    bool findLink(const QUrl &url, multidocument::render::PackageReference &reference) const;

    void ensureCurrent();

    void refresh();

    void reset();

signals:
    void diagnostic(const QString &message);

    void buildStarted(quint64 revision);

    void buildFinished(quint64 revision, bool published);

    void linkActivated(const QUrl &url);

protected:
    void showEvent(QShowEvent *event) override;

    void hideEvent(QHideEvent *event) override;

private:
    void invalidate();

    void schedule();

    void rebuild(bool force);

    void publish(std::unique_ptr<multidocument::render::RenderResult> next, const QString &mainId);

    void updateStatus();

    multidocument::MultiDocumentSession &session;
    std::shared_ptr<const multidocument::render::Renderer> renderer;
    QTextBrowser *textBrowser;
    QLabel *status;
    QTimer timer;
    std::unique_ptr<multidocument::render::RenderResult> candidate;
    QString targetId;
    QString requestedObjectId;
    QString failure;
    quint64 renderedRevision = 0;
    bool stale = true;
    bool building = false;
    bool refreshAgain = false;
};

} // namespace multidocument
