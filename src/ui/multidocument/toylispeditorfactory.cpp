#include "toylispeditorfactory.h"
#include "multidocument/render/toylisprenderer.h"
#include "multidocument/sanskrit/profile.h"
#include "multidocumenteditor.h"
#include "ui/editor.h"

ToyLispEditorAdapter::ToyLispEditorAdapter(
    Editor &editor, const std::shared_ptr<multidocument::ObjectSession> &content)
    : SourceEditorAdapter(editor, content)
{}

ToyLispEditorAdapter::~ToyLispEditorAdapter()
{
    cancelPendingWork();
}

Editor *ToyLispEditorAdapter::toyLispEditor() const
{
    return qobject_cast<Editor *>(editor());
}

void ToyLispEditorAdapter::cancelPendingWork()
{
    if (auto *source = toyLispEditor()) {
        source->cancelEvaluations();
        source->cancelMacro();
    }
}

void ToyLispEditorAdapter::setTextPointSize(qreal pointSize)
{
    if (auto *source = toyLispEditor())
        source->setTextPointSize(pointSize);
}

void ToyLispEditorAdapter::resetTextSize()
{
    if (auto *source = toyLispEditor())
        source->resetTextSize();
}

ToyLispEditorFactory::ToyLispEditorFactory(EvaluatorRegistry &registry)
    : registry(registry)
{}

std::unique_ptr<multidocument::SourceEditorAdapter> ToyLispEditorFactory::build(
    const multidocument::SourceEditorRequest &request, QString &) const
{
    auto *editor = new Editor(registry, request.document, request.content, request.parent);
    editor->crlf = request.content->usesCrlf();
    return std::make_unique<ToyLispEditorAdapter>(*editor, request.content);
}

multidocument::MultiDocumentEditorOptions toylisp::multiDocumentEditorOptions(
    EvaluatorRegistry &registry,
    const multidocument::ArchiveStore &store,
    std::shared_ptr<const multidocument::render::Renderer> renderer)
{
    multidocument::MultiDocumentEditorOptions options;
    options.archiveStore = store;
    options.editorFactory = std::make_shared<ToyLispEditorFactory>(registry);
    options.renderer = renderer ? std::move(renderer)
                                : std::make_shared<multidocument::render::ToyLispRenderer>();
    options.initialDocument = SanskritProfile::newDocument();
    options.localStateStorage
        = std::make_shared<multidocument::SettingsStateStorage>("ToyLisp", "ToyLisp");
    options.viewFont = QFont("DejaVu Sans", 12);
    return options;
}
