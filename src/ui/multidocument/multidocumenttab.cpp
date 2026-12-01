#include "multidocumenttab.h"

#include "multidocumenteditor.h"
#include "toylispeditorfactory.h"
#include "ui/editor.h"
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
    connect(
        &editor, &MultiDocumentEditor::activeEditorChanged, this, &DocumentTab::activeEditorChanged);
    connect(&editor, &MultiDocumentEditor::diagnostic, this, &DocumentTab::diagnostic);
    connect(&editor, &MultiDocumentEditor::navigationChanged, this, &DocumentTab::navigationChanged);
    connect(
        &editor,
        &MultiDocumentEditor::editorCreated,
        this,
        [this](multidocument::SourceEditorAdapter *source) {
            if (auto *adapter = qobject_cast<ToyLispEditorAdapter *>(source))
                observeEditor(*adapter->toyLispEditor());
        });
    for (auto *source : textEditors())
        observeEditor(*source);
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
    auto *adapter = editor ? qobject_cast<ToyLispEditorAdapter *>(editor->activeEditorAdapter())
                           : nullptr;
    return adapter ? adapter->toyLispEditor() : nullptr;
}

QList<Editor *> MultiDocumentTab::textEditors() const
{
    QList<Editor *> result;
    if (editor) {
        for (auto *source : editor->editorAdapters()) {
            if (auto *adapter = qobject_cast<ToyLispEditorAdapter *>(source)) {
                if (auto *target = adapter->toyLispEditor())
                    result.append(target);
            }
        }
    }
    return result;
}

bool MultiDocumentTab::canNavigateBack() const
{
    return editor && editor->canNavigateBack();
}

bool MultiDocumentTab::canNavigateForward() const
{
    return editor && editor->canNavigateForward();
}

void MultiDocumentTab::navigateBack()
{
    if (editor)
        editor->navigateBack();
}

void MultiDocumentTab::navigateForward()
{
    if (editor)
        editor->navigateForward();
}

void MultiDocumentTab::saveDisplayState()
{
    if (editor)
        editor->saveDisplayState();
}

QString MultiDocumentTab::editorDiagnostic(Editor &source, const QString &message) const
{
    if (editor) {
        const auto id = source.property("multiDocumentObjectId").toString();
        for (const auto &metadata : editor->documentSession().manifest().objects) {
            if (metadata.id == id)
                return metadata.path + QStringLiteral(": ") + message;
        }
    }
    return message;
}
