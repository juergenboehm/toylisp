#include "testeditorfactory.h"

std::unique_ptr<multidocument::SourceEditorAdapter> FixtureEditorFactory::build(
    const multidocument::SourceEditorRequest &request, QString &) const
{
    auto *editor = new QPlainTextEdit(request.parent);
    editor->setDocument(&request.document);
    editor->setObjectName("externalSourceEditor");
    return std::make_unique<multidocument::SourceEditorAdapter>(*editor, request.content);
}
