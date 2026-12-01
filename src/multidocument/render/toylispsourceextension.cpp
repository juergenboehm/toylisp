#include "toylispsourceextension_p.h"

#include "evaluationrenderer.h"

namespace multidocument::render {

StoredEvaluationContent::StoredEvaluationContent(
    std::shared_ptr<const StoredEvaluation> value,
    std::shared_ptr<const EvaluationOutputRenderer> outputRenderer)
    : stored(std::move(value))
    , outputRenderer(std::move(outputRenderer))
{}

bool StoredEvaluationContent::render(QString &html, Diagnostic &) const
{
    html = StoredEvaluationRenderer::render(*stored, outputRenderer.get());
    return true;
}

const StoredEvaluation &StoredEvaluationContent::value() const
{
    return *stored;
}

ToyLispSourceReader::ToyLispSourceReader(
    const SourceInput &source, std::shared_ptr<const EvaluationOutputRenderer> outputRenderer)
    : source(source)
    , index(this->source)
    , outputRenderer(std::move(outputRenderer))
{}

SourceMatchStatus ToyLispSourceReader::match(
    const SourceExtensionContext &context, SourceExtensionMatch &output, Diagnostic &) const
{
    const int position = context.offset;
    if (position < 0 || position >= source.text.size() || source.text[position] != '>')
        return SourceMatchStatus::NoMatch;
    const auto *stored = index.at(position);
    if (!stored)
        return SourceMatchStatus::NoMatch;
    output
        = {stored->end,
           std::make_shared<StoredEvaluationContent>(stored->evaluation, outputRenderer)};
    return SourceMatchStatus::Matched;
}

ToyLispSourceExtension::ToyLispSourceExtension(
    std::shared_ptr<const EvaluationOutputRenderer> outputRenderer)
    : outputRenderer(std::move(outputRenderer))
{}

std::unique_ptr<SourceExtensionReader> ToyLispSourceExtension::prepare(
    const SourceInput &source, Diagnostic &) const
{
    return std::make_unique<ToyLispSourceReader>(source, outputRenderer);
}

QString ToyLispSourceExtension::styleSheet() const
{
    return StoredEvaluationRenderer::styleSheet();
}

SourceExtensions toyLispSourceExtensions()
{
    return {std::make_shared<ToyLispSourceExtension>()};
}

} // namespace multidocument::render
