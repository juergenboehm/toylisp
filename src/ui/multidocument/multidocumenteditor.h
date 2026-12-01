#pragma once

#include "displaystate.h"
#include "multidocument/multidocumentsession.h"
#include "multidocument/sourceeditorfactory.h"
#include "navigation.h"
#include <QHash>
#include <QIcon>
#include <QPointer>
#include <QWidget>

class QAction;
class QComboBox;
class QLabel;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QToolBar;
class EvaluatorRegistry;
class ObjectView;
class OverallView;
class ImageView;

namespace multidocument::render {
class Renderer;
}

class MultiDocumentEditor : public QWidget
{
    Q_OBJECT

public:
    explicit MultiDocumentEditor(
        QWidget *parent = nullptr,
        const multidocument::ArchiveStore &store = multidocument::ArchiveStore(),
        std::shared_ptr<const multidocument::render::Renderer> renderer = {},
        std::shared_ptr<const multidocument::SourceEditorFactory> editorFactory = {},
        const multidocument::MultiDocument &initialDocument = multidocument::MultiDocument());

    explicit MultiDocumentEditor(
        EvaluatorRegistry &registry,
        QWidget *parent = nullptr,
        const multidocument::ArchiveStore &store = multidocument::ArchiveStore(),
        std::shared_ptr<const multidocument::render::Renderer> renderer = {});

    ~MultiDocumentEditor() override;

    multidocument::MultiDocumentSession &documentSession();

    const multidocument::MultiDocumentSession &documentSession() const;

    bool load(const QString &path, QString &error);

    bool save(const QString &path, QString &error);

    void saveDisplayState();

    bool openObject(const QString &id, QString &error);

    QPlainTextEdit *activeEditor() const;

    multidocument::SourceEditorAdapter *activeEditorAdapter() const;

    QList<multidocument::SourceEditorAdapter *> editorAdapters() const;

    QList<QPlainTextEdit *> textEditors() const;

    void showFiles();

    void showOverallView();

    void refreshOverallView();

    bool canNavigateBack() const;

    bool canNavigateForward() const;

    void navigateBack();

    void navigateForward();

    void showMainDocument();

    void editViewObject();

    bool followLink(const QUrl &url, QString &error);

    void setExternalUrlOpener(ExternalUrlOpener opener);

    QString selectedObjectId() const;

signals:
    void documentStateChanged();

    void activeEditorChanged();

    void editorCreated(multidocument::SourceEditorAdapter *editor);

    void diagnostic(const QString &message);

    void navigationChanged();

protected:
    void showEvent(QShowEvent *event) override;

private:
    multidocument::SourceEditorAdapter *editorAdapter(QWidget *page) const;

    DisplayState captureDisplayState() const;

    DisplayPageState pageState(QWidget &page, DisplayKind kind, const QString &id) const;

    bool compatibleDisplayState(const DisplayPageState &state) const;

    void restoreSavedDisplayState();

    void restorePendingPage(QWidget &page, DisplayKind kind, const QString &id, bool position = true);

    void applyPageState(QWidget &page, const DisplayPageState &state, bool position);

    void restorePagePosition(QWidget &page, const DisplayPageState &state);

    void advanceDisplayTarget();

    void refreshContents();

    OverallView *ensureOverallView();

    OverallView *contentView(const QString &objectId);

    void connectView(OverallView &view);

    bool activateObject(const QString &id, QString &error, bool preserveOnError);

    void clearNavigation();

    void rememberPosition();

    NavigationPosition capturePosition(QWidget *page = nullptr) const;

    void restorePosition(const NavigationPosition &position, QWidget *page = nullptr);

    NavigationTarget targetFor(const OverallView &view) const;

    bool displays(const NavigationTarget &target) const;

    void recordVisit(const NavigationTarget &target, bool branch = false);

    bool visit(
        const NavigationTarget &target,
        QString &error,
        const NavigationPosition *position = nullptr);

    void moveHistory(int step);

    void reportNavigationError(const QString &error);

    std::optional<multidocument::ObjectMetadata> navigationObject(const QString &id) const;

    void updateFileRows();

    void updateActions();

    void selectObject(const QString &id);

    void openSelected();

    void createActions(QToolBar &toolbar);

    void newFile();

    void importFiles();

    void exportFile();

    void renameFile();

    void deleteFile();

    void replaceFile();

    void useAsMain();

    void useAsStyleSheet();

    void undoFileAction();

    void redoFileAction();

    void reportError(const QString &error);

    multidocument::ConflictResolver conflictResolver(bool &cancelled);

    static multidocument::ObjectType typeForFile(const QString &path);

    static bool readFile(const QString &path, QByteArray &data, QString &error);

    QIcon objectIcon(multidocument::ObjectType type) const;

    ImageView *imagePage(
        const multidocument::ObjectMetadata &metadata,
        const std::shared_ptr<multidocument::ObjectSession> &content,
        QString &error);

    multidocument::ArchiveStore store;
    multidocument::MultiDocumentSession session;
    std::shared_ptr<const multidocument::SourceEditorFactory> editorFactory;
    std::shared_ptr<const multidocument::render::Renderer> renderer;
    QHash<multidocument::ObjectSession *, QPointer<ObjectView>> views;
    QHash<QString, QTreeWidgetItem *> rows;
    QComboBox *objects;
    QTreeWidget *files;
    QStackedWidget *pages;
    QWidget *filePage;
    QLabel *summary;
    QLabel *resourceError;
    OverallView *overallView = nullptr;
    QHash<QString, OverallView *> contentViews;
    QVector<NavigationEntry> navigationHistory;
    int navigationIndex = -1;
    ExternalUrlOpener externalUrlOpener;
    QVector<DisplayPageState> pendingDisplayPages;
    std::optional<DisplayPageState> pendingActiveDisplay;
    quint64 displayRestoreGeneration = 0;
    bool restoringDisplay = false;
    QAction *overallAction;
    QAction *homeAction;
    QAction *editViewAction;
    QAction *filesAction;
    QAction *openAction;
    QAction *exportAction;
    QAction *renameAction;
    QAction *deleteAction;
    QAction *replaceAction;
    QAction *mainAction;
    QAction *styleAction;
    QAction *undoAction;
    QAction *redoAction;
    QString openedObjectId;
    bool viewingObject = false;
    bool loading = false;
    bool destroying = false;
};
