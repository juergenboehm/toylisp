#include "multidocument/overallview.h"
#include "multidocumenteditor_p.h"

#include "multidocument/documentlimits.h"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeDatabase>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QToolBar>
#include <QToolButton>

namespace multidocument {
using namespace detail;

void MultiDocumentEditor::createActions(QToolBar &toolbar)
{
    auto add = [&](const QString &text, const char *name, QStyle::StandardPixmap icon, auto slot) {
        auto *action = toolbar.addAction(style()->standardIcon(icon), text);
        action->setObjectName(name);
        connect(action, &QAction::triggered, this, slot);
        return action;
    };
    d->openAction = add(
        tr("Open selected file"),
        "multiDocumentOpenObjectAction",
        QStyle::SP_DialogOpenButton,
        &MultiDocumentEditor::openSelected);
    add(tr("New file…"),
        "multiDocumentNewFileAction",
        QStyle::SP_FileIcon,
        &MultiDocumentEditor::newFile);
    add(tr("Import files…"),
        "multiDocumentImportAction",
        QStyle::SP_ArrowDown,
        &MultiDocumentEditor::importFiles);
    d->exportAction = add(
        tr("Export selected file…"),
        "multiDocumentExportAction",
        QStyle::SP_ArrowUp,
        &MultiDocumentEditor::exportFile);
    d->renameAction = add(
        tr("Rename file…"),
        "multiDocumentRenameAction",
        QStyle::SP_FileDialogDetailedView,
        &MultiDocumentEditor::renameFile);
    d->replaceAction = add(
        tr("Replace file…"),
        "multiDocumentReplaceAction",
        QStyle::SP_BrowserReload,
        &MultiDocumentEditor::replaceFile);
    d->deleteAction = add(
        tr("Delete file"),
        "multiDocumentDeleteAction",
        QStyle::SP_TrashIcon,
        &MultiDocumentEditor::deleteFile);
    d->mainAction = add(
        tr("Use as main document"),
        "multiDocumentSetMainAction",
        QStyle::SP_DialogApplyButton,
        &MultiDocumentEditor::useAsMain);
    d->mainAction->setCheckable(true);
    d->styleAction = add(
        tr("Use as stylesheet"),
        "multiDocumentSetStyleAction",
        QStyle::SP_FileDialogInfoView,
        &MultiDocumentEditor::useAsStyleSheet);
    d->styleAction->setCheckable(true);
    toolbar.addSeparator();
    d->undoAction = toolbar.addAction(
        QIcon(":/multidocument/icons/file-undo.svg"), tr("Dateiaktion rückgängig"));
    d->undoAction->setObjectName("multiDocumentUndoFileAction");
    connect(d->undoAction, &QAction::triggered, this, &MultiDocumentEditor::undoFileAction);
    d->redoAction = toolbar.addAction(
        QIcon(":/multidocument/icons/file-redo.svg"), tr("Dateiaktion wiederholen"));
    d->redoAction->setObjectName("multiDocumentRedoFileAction");
    connect(d->redoAction, &QAction::triggered, this, &MultiDocumentEditor::redoFileAction);
    toolbar.addSeparator();
    d->overallAction = add(
        tr("Overall view"),
        "multiDocumentOverallViewAction",
        QStyle::SP_FileDialogContentsView,
        &MultiDocumentEditor::showOverallView);
    d->overallAction->setCheckable(true);
    add(tr("Refresh view"),
        "multiDocumentRefreshViewAction",
        QStyle::SP_BrowserReload,
        &MultiDocumentEditor::refreshOverallView);
    auto *navigationAction
        = toolbar.addAction(style()->standardIcon(QStyle::SP_DirHomeIcon), tr("Navigation"));
    navigationAction->setObjectName("multiDocumentNavigationMenuAction");
    auto *menu = new QMenu(&toolbar);
    menu->setObjectName("multiDocumentNavigationMenu");
    d->homeAction
        = menu->addAction(style()->standardIcon(QStyle::SP_DirHomeIcon), tr("Zum Hauptdokument"));
    d->homeAction->setObjectName("multiDocumentHomeAction");
    d->editViewAction = menu->addAction(tr("Objekt bearbeiten"));
    d->editViewAction->setObjectName("multiDocumentEditViewObjectAction");
    connect(d->homeAction, &QAction::triggered, this, &MultiDocumentEditor::showMainDocument);
    connect(d->editViewAction, &QAction::triggered, this, &MultiDocumentEditor::editViewObject);
    navigationAction->setMenu(menu);
    auto *navigation = qobject_cast<QToolButton *>(toolbar.widgetForAction(navigationAction));
    navigation->setObjectName("multiDocumentNavigationMenuButton");
    navigation->setPopupMode(QToolButton::InstantPopup);
}

void MultiDocumentEditor::updateActions()
{
    d->overallAction->setChecked(d->overallView && d->pages->currentWidget() == d->overallView);
    const auto manifest = d->session.manifest();
    d->homeAction->setEnabled(!manifest.mainObjectId.isEmpty());
    auto *view = qobject_cast<OverallView *>(d->pages->currentWidget());
    const auto editable = navigationObject(view ? view->displayedObjectId() : selectedObjectId());
    d->editViewAction->setEnabled(editable && isTextObject(editable->type));
    const auto id = selectedObjectId();
    bool present = false;
    ObjectType type = ObjectType::Binary;
    for (const auto &metadata : manifest.objects) {
        if (metadata.id == id) {
            present = true;
            type = metadata.type;
        }
    }
    for (auto *action :
         {d->openAction, d->exportAction, d->renameAction, d->deleteAction, d->replaceAction})
        action->setEnabled(present);
    d->mainAction->setEnabled(present && (type == ObjectType::Text || type == ObjectType::Html));
    d->mainAction->setChecked(present && id == manifest.mainObjectId);
    d->styleAction->setEnabled(present && type == ObjectType::Css);
    d->styleAction->setChecked(present && id == manifest.styleSheetObjectId);
    d->undoAction->setEnabled(d->session.canUndoFileAction());
    d->redoAction->setEnabled(d->session.canRedoFileAction());
    d->undoAction->setToolTip(
        d->session.canUndoFileAction()
            ? tr("Dateiaktion rückgängig: %1").arg(d->session.undoFileActionText())
            : tr("Dateiaktion rückgängig"));
    d->redoAction->setToolTip(
        d->session.canRedoFileAction()
            ? tr("Dateiaktion wiederholen: %1").arg(d->session.redoFileActionText())
            : tr("Dateiaktion wiederholen"));
}

void MultiDocumentEditor::reportError(const QString &error)
{
    emit diagnostic(error);
    QMessageBox message(QMessageBox::Warning, tr("File action failed"), error, QMessageBox::Ok, this);
    message.setTextFormat(Qt::PlainText);
    message.exec();
}

ConflictResolver MultiDocumentEditor::conflictResolver(bool &cancelled)
{
    return [this, &cancelled](const ObjectInput &input, const ObjectMetadata &) {
        QMessageBox message(
            QMessageBox::Question,
            tr("File already exists"),
            tr("A file named %1 already exists.").arg(input.path),
            QMessageBox::Cancel,
            this);
        message.setObjectName("multiDocumentConflictDialog");
        message.setTextFormat(Qt::PlainText);
        auto *replace = message.addButton(tr("Replace"), QMessageBox::AcceptRole);
        auto *rename = message.addButton(tr("Choose another name…"), QMessageBox::ActionRole);
        message.exec();
        if (message.clickedButton() == replace)
            return ConflictResolution{ConflictAction::Replace, {}};
        if (message.clickedButton() == rename) {
            bool accepted = false;
            const auto path = QInputDialog::getText(
                this,
                tr("Choose another name"),
                tr("Internal file path:"),
                QLineEdit::Normal,
                input.path,
                &accepted);
            if (accepted)
                return ConflictResolution{ConflictAction::Rename, path};
        }
        cancelled = true;
        return ConflictResolution{};
    };
}

void MultiDocumentEditor::newFile()
{
    QDialog dialog(this);
    dialog.setObjectName("multiDocumentNewFileDialog");
    dialog.setWindowTitle(tr("New file"));
    QFormLayout layout(&dialog);
    QLineEdit path;
    path.setObjectName("newObjectPath");
    path.setText("untitled.txt");
    QComboBox type;
    type.setObjectName("newObjectType");
    type.addItem(tr("Text"), int(ObjectType::Text));
    type.addItem(tr("HTML source"), int(ObjectType::Html));
    type.addItem(tr("Stylesheet"), int(ObjectType::Css));
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout.addRow(tr("Internal file path:"), &path);
    layout.addRow(tr("Type:"), &type);
    layout.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString id;
    QString error;
    bool cancelled = false;
    if (d->session.createObject(
            path.text(),
            ObjectType(type.currentData().toInt()),
            id,
            error,
            conflictResolver(cancelled))) {
        if (!openObject(id, error))
            reportError(error);
    } else if (!cancelled)
        reportError(error);
}

ObjectType MultiDocumentEditor::typeForFile(const QString &path)
{
    const auto suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "html" || suffix == "htm")
        return ObjectType::Html;
    if (suffix == "css")
        return ObjectType::Css;
    const auto mime = QMimeDatabase().mimeTypeForFile(path);
    if (mime.name().startsWith("image/"))
        return ObjectType::Image;
    if (mime.name().startsWith("audio/"))
        return ObjectType::Audio;
    if (mime.name().startsWith("text/") || mime.inherits("text/plain") || suffix == "md"
        || suffix == "tex" || suffix == "lisp" || suffix == "json")
        return ObjectType::Text;
    return ObjectType::Binary;
}

bool MultiDocumentEditor::readFile(const QString &path, QByteArray &data, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    const auto bytes = file.read(DocumentLimits::maxObjectBytes + 1);
    if (file.error() != QFileDevice::NoError) {
        error = file.errorString();
        return false;
    }
    if (!file.atEnd() || bytes.size() > DocumentLimits::maxObjectBytes) {
        error = tr("The file exceeds the object byte limit.");
        return false;
    }
    data = bytes;
    return true;
}

void MultiDocumentEditor::importFiles()
{
    const auto paths = QFileDialog::getOpenFileNames(this, tr("Import files"));
    if (paths.isEmpty())
        return;
    QVector<FileImport> sources;
    for (const auto &path : paths)
        sources.append(FileImport{path, QFileInfo(path).fileName(), typeForFile(path)});
    QStringList ids;
    QString error;
    bool cancelled = false;
    if (d->session.importFiles(sources, ids, error, conflictResolver(cancelled))) {
        if (!ids.isEmpty() && !openObject(ids.first(), error))
            reportError(error);
    } else if (!cancelled)
        reportError(error);
}

void MultiDocumentEditor::exportFile()
{
    const auto id = selectedObjectId();
    QString name;
    for (const auto &metadata : d->session.manifest().objects) {
        if (metadata.id == id)
            name = QFileInfo(metadata.path).fileName();
    }
    for (auto *editor : editorAdapters())
        editor->cancelPendingWork();
    const auto path = QFileDialog::getSaveFileName(this, tr("Export file"), name);
    if (path.isEmpty())
        return;
    QString error;
    if (!d->session.exportObject(path, id, d->store, error))
        reportError(error);
}

void MultiDocumentEditor::renameFile()
{
    const auto id = selectedObjectId();
    QString currentPath;
    for (const auto &metadata : d->session.manifest().objects) {
        if (metadata.id == id)
            currentPath = metadata.path;
    }
    bool accepted = false;
    const auto path = QInputDialog::getText(
        this,
        tr("Rename file"),
        tr("Internal file path:"),
        QLineEdit::Normal,
        currentPath,
        &accepted);
    if (!accepted)
        return;
    QString error;
    bool cancelled = false;
    if (!d->session.renameObject(id, path, error, conflictResolver(cancelled)) && !cancelled)
        reportError(error);
}

void MultiDocumentEditor::deleteFile()
{
    QString error;
    if (!d->session.removeObject(selectedObjectId(), error))
        reportError(error);
}

void MultiDocumentEditor::replaceFile()
{
    const auto id = selectedObjectId();
    const auto path = QFileDialog::getOpenFileName(this, tr("Replace file"));
    if (path.isEmpty())
        return;
    QByteArray data;
    QString error;
    if (!readFile(path, data, error)
        || !d->session.replaceObject(id, typeForFile(path), data, error))
        reportError(error);
}

void MultiDocumentEditor::useAsMain()
{
    QString error;
    if (!d->session.setMainObjectId(selectedObjectId(), error))
        reportError(error);
    updateActions();
}

void MultiDocumentEditor::useAsStyleSheet()
{
    QString error;
    if (!d->session.setStyleSheetObjectId(selectedObjectId(), error))
        reportError(error);
    updateActions();
}

void MultiDocumentEditor::undoFileAction()
{
    QString error;
    if (!d->session.undoFileAction(error))
        reportError(error);
}

void MultiDocumentEditor::redoFileAction()
{
    QString error;
    if (!d->session.redoFileAction(error))
        reportError(error);
}

} // namespace multidocument
