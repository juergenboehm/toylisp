#pragma once

#include "multidocument/editoroptions.h"
#include "multidocument/sourceeditorfactory.h"

class Editor;
class EvaluatorRegistry;

class ToyLispEditorAdapter final : public multidocument::SourceEditorAdapter
{
    Q_OBJECT

public:
    ToyLispEditorAdapter(
        Editor &editor, const std::shared_ptr<multidocument::ObjectSession> &content);

    ~ToyLispEditorAdapter() override;

    Editor *toyLispEditor() const;

    void cancelPendingWork() override;

    void setTextPointSize(qreal pointSize) override;

    void resetTextSize() override;
};

class ToyLispEditorFactory final : public multidocument::SourceEditorFactory
{
public:
    explicit ToyLispEditorFactory(EvaluatorRegistry &registry);

protected:
    std::unique_ptr<multidocument::SourceEditorAdapter> build(
        const multidocument::SourceEditorRequest &request, QString &error) const override;

private:
    EvaluatorRegistry &registry;
};

namespace toylisp {

multidocument::MultiDocumentEditorOptions multiDocumentEditorOptions(
    EvaluatorRegistry &registry,
    const multidocument::ArchiveStore &store = multidocument::ArchiveStore(),
    std::shared_ptr<const multidocument::render::Renderer> renderer = {});

} // namespace toylisp
