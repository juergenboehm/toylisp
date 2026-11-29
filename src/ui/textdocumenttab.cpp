#include "textdocumenttab.h"

#include "editor.h"
#include <QFileInfo>

TextDocumentTab::TextDocumentTab(Editor &editor, const QString &untitledName)
    : DocumentTab(editor)
    , editor(&editor)
    , untitledName(untitledName)
{
    observeEditor(editor);
    connect(
        editor.document(),
        &QTextDocument::modificationChanged,
        this,
        &DocumentTab::documentStateChanged);
}

QString TextDocumentTab::documentPath() const
{
    return editor ? editor->filePath : QString();
}

QString TextDocumentTab::displayName() const
{
    const auto path = documentPath();
    return path.isEmpty() ? untitledName : QFileInfo(path).fileName();
}

bool TextDocumentTab::isModified() const
{
    return editor && editor->document()->isModified();
}

bool TextDocumentTab::load(const QString &path, QString &error)
{
    if (!editor) {
        error = tr("The text editor is no longer available.");
        return false;
    }
    if (!editor->load(path, error))
        return false;
    emit documentStateChanged();
    emit textActionsChanged();
    return true;
}

bool TextDocumentTab::save(const QString &path, QString &error)
{
    if (!editor) {
        error = tr("The text editor is no longer available.");
        return false;
    }
    if (!editor->save(path, error))
        return false;
    emit documentStateChanged();
    return true;
}

QString TextDocumentTab::saveDialogTitle() const
{
    return tr("Save text file");
}

Editor *TextDocumentTab::activeEditor() const
{
    return editor.data();
}

QList<Editor *> TextDocumentTab::textEditors() const
{
    return editor ? QList<Editor *>{editor.data()} : QList<Editor *>();
}
