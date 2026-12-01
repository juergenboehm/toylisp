#include "multidocument/sourceeditorfactory.h"

#include <QPlainTextDocumentLayout>

namespace multidocument {

SourceEditorFactory::~SourceEditorFactory() = default;

std::unique_ptr<SourceEditorAdapter> SourceEditorFactory::create(
    const std::shared_ptr<ObjectSession> &content,
    const ObjectMetadata &metadata,
    QWidget *parent,
    QString &error) const
{
    error.clear();
    if (!content || !content->isActive() || !isTextObject(metadata.type)) {
        error = "The source editor requires active text content.";
        return {};
    }
    auto *document = content->textDocument(error);
    if (!document)
        return {};
    if (!qobject_cast<QPlainTextDocumentLayout *>(document->documentLayout()))
        document->setDocumentLayout(new QPlainTextDocumentLayout(document));
    auto result = build({*document, content, metadata, parent}, error);
    if (!result || !error.isEmpty()) {
        if (result)
            result->cancelPendingWork();
        if (error.isEmpty())
            error = "The source editor factory returned no editor.";
        return {};
    }
    if (!result->editor() || result->editor()->document() != document
        || result->content() != content || result->parent()
        || result->editor()->parentWidget() != parent) {
        result->cancelPendingWork();
        error = "The source editor factory returned an invalid source binding or ownership.";
        return {};
    }
    result->activate();
    return result;
}

std::unique_ptr<SourceEditorAdapter> PlainTextEditorFactory::build(
    const SourceEditorRequest &request, QString &) const
{
    auto *editor = new QPlainTextEdit(request.parent);
    editor->setDocument(&request.document);
    return std::make_unique<SourceEditorAdapter>(*editor, request.content);
}

} // namespace multidocument
