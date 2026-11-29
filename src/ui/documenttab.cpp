#include "documenttab.h"

#include "editor.h"

DocumentTab::DocumentTab(QWidget &widget)
    : QObject(&widget)
    , tabWidget(&widget)
{}

DocumentTab::~DocumentTab() = default;

QWidget *DocumentTab::widget() const
{
    return tabWidget.data();
}

QString DocumentTab::saveDialogTitle() const
{
    return tr("Save document");
}

QString DocumentTab::fileDialogFilter() const
{
    return {};
}

QString DocumentTab::defaultSuffix() const
{
    return {};
}

bool DocumentTab::canNavigateBack() const
{
    return false;
}

bool DocumentTab::canNavigateForward() const
{
    return false;
}

void DocumentTab::navigateBack() {}

void DocumentTab::navigateForward() {}

void DocumentTab::saveDisplayState() {}

int DocumentTab::activeEvaluationCount() const
{
    int count = 0;
    for (const auto *editor : textEditors()) {
        if (editor)
            count += editor->activeEvaluationCount();
    }
    return count;
}

int DocumentTab::activeMacroCount() const
{
    int count = 0;
    for (const auto *editor : textEditors()) {
        if (editor)
            count += editor->macroIsRunning();
    }
    return count;
}

void DocumentTab::cancelPendingWork()
{
    for (auto *editor : textEditors()) {
        if (editor) {
            editor->cancelEvaluations();
            editor->cancelMacro();
        }
    }
}

void DocumentTab::cancelMacros()
{
    for (auto *editor : textEditors()) {
        if (editor)
            editor->cancelMacro();
    }
}

void DocumentTab::observeEditor(Editor &editor)
{
    if (observedEditors.contains(&editor))
        return;
    observedEditors.insert(&editor);
    connect(&editor, &Editor::diagnostic, this, [this, source = &editor](const QString &message) {
        emit diagnostic(editorDiagnostic(*source, message));
    });
    connect(&editor, &Editor::evaluationActivityChanged, this, &DocumentTab::activityChanged);
    connect(&editor, &Editor::macroActivityChanged, this, &DocumentTab::activityChanged);
    connect(&editor, &Editor::selectionChanged, this, &DocumentTab::textActionsChanged);
    connect(&editor, &QObject::destroyed, this, [this, source = &editor] {
        observedEditors.remove(source);
        if (tabWidget) {
            emit activeEditorChanged();
            emit activityChanged();
        }
    });
}

QString DocumentTab::editorDiagnostic(Editor &, const QString &message) const
{
    return message;
}
