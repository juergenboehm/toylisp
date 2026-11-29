#include "multidocumenttab.h"

#include "multidocumenteditor.h"
#include <QFileInfo>

MultiDocumentTab::MultiDocumentTab(MultiDocumentEditor &editor, const QString &untitledName)
    : DocumentTab(editor)
    , editor(&editor)
    , untitledName(untitledName)
{
    connect(
        &editor,
        &MultiDocumentEditor::documentStateChanged,
        this,
        &DocumentTab::documentStateChanged);
}

QString MultiDocumentTab::documentPath() const
{
    return editor ? editor->documentSession().filePath() : QString();
}

QString MultiDocumentTab::displayName() const
{
    const auto path = documentPath();
    return path.isEmpty() ? untitledName : QFileInfo(path).fileName();
}

bool MultiDocumentTab::isModified() const
{
    return editor && editor->documentSession().isModified();
}

bool MultiDocumentTab::load(const QString &path, QString &error)
{
    if (!editor) {
        error = tr("The MultiDocument is no longer available.");
        return false;
    }
    return editor->load(path, error);
}

bool MultiDocumentTab::save(const QString &path, QString &error)
{
    if (!editor) {
        error = tr("The MultiDocument is no longer available.");
        return false;
    }
    return editor->save(path, error);
}

QString MultiDocumentTab::saveDialogTitle() const
{
    return tr("Save MultiDocument");
}

QString MultiDocumentTab::fileDialogFilter() const
{
    return tr("MultiDocument archives (*.zip);;All files (*)");
}

QString MultiDocumentTab::defaultSuffix() const
{
    return QStringLiteral("zip");
}

Editor *MultiDocumentTab::activeEditor() const
{
    return nullptr;
}

QList<Editor *> MultiDocumentTab::textEditors() const
{
    return {};
}
