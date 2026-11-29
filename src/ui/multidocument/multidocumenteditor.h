#pragma once

#include "multidocument/multidocumentsession.h"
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
class Editor;
class EvaluatorRegistry;
class ObjectView;
class OverallView;
class ImageView;

class MultiDocumentEditor : public QWidget
{
    Q_OBJECT

public:
    explicit MultiDocumentEditor(
        EvaluatorRegistry &registry,
        QWidget *parent = nullptr,
        const multidocument::ArchiveStore &store = multidocument::ArchiveStore());

    ~MultiDocumentEditor() override;

    multidocument::MultiDocumentSession &documentSession();

    const multidocument::MultiDocumentSession &documentSession() const;

    bool load(const QString &path, QString &error);

    bool save(const QString &path, QString &error);

    bool openObject(const QString &id, QString &error);

    Editor *activeEditor() const;

    QList<Editor *> textEditors() const;

    void showFiles();

    void showOverallView();

    void refreshOverallView();

    QString selectedObjectId() const;

signals:
    void documentStateChanged();

    void activeEditorChanged();

    void editorCreated(Editor *editor);

    void diagnostic(const QString &message);

private:
    void refreshContents();

    OverallView *ensureOverallView();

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

    EvaluatorRegistry &registry;
    multidocument::ArchiveStore store;
    multidocument::MultiDocumentSession session;
    QHash<multidocument::ObjectSession *, QPointer<ObjectView>> views;
    QHash<QString, QTreeWidgetItem *> rows;
    QComboBox *objects;
    QTreeWidget *files;
    QStackedWidget *pages;
    QWidget *filePage;
    QLabel *summary;
    QLabel *resourceError;
    OverallView *overallView = nullptr;
    QAction *overallAction;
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
