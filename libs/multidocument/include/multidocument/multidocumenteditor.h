#pragma once

#include "editoroptions.h"
#include "multidocumentsession.h"
#include <QIcon>
#include <QWidget>

class QToolBar;

namespace multidocument {
class OverallView;
class ImageView;
namespace detail {
struct MultiDocumentEditorPrivate;
struct DisplayState;
struct DisplayPageState;
enum class DisplayKind;
struct NavigationPosition;
struct NavigationTarget;
} // namespace detail

class MULTIDOCUMENT_WIDGETS_EXPORT MultiDocumentEditor : public QWidget
{
    Q_OBJECT

public:
    explicit MultiDocumentEditor(
        QWidget *parent = nullptr, const MultiDocumentEditorOptions &options = {});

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
    using DisplayState = detail::DisplayState;
    using DisplayPageState = detail::DisplayPageState;
    using DisplayKind = detail::DisplayKind;
    using NavigationPosition = detail::NavigationPosition;
    using NavigationTarget = detail::NavigationTarget;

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

    std::unique_ptr<detail::MultiDocumentEditorPrivate> d;
};

} // namespace multidocument
