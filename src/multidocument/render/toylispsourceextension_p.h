#pragma once

#include "evaluationblocks_p.h"
#include "toylispsourceextension.h"

namespace multidocument::render {

class StoredEvaluationContent final : public SourceExtensionContent
{
public:
    StoredEvaluationContent(
        std::shared_ptr<const StoredEvaluation> value,
        std::shared_ptr<const EvaluationOutputRenderer> outputRenderer);

    bool render(QString &html, Diagnostic &error) const override;

    const StoredEvaluation &value() const;

private:
    std::shared_ptr<const StoredEvaluation> stored;
    std::shared_ptr<const EvaluationOutputRenderer> outputRenderer;
};

class ToyLispSourceReader final : public SourceExtensionReader
{
public:
    ToyLispSourceReader(
        const SourceInput &source, std::shared_ptr<const EvaluationOutputRenderer> outputRenderer);

    SourceMatchStatus match(
        const SourceExtensionContext &context,
        SourceExtensionMatch &output,
        Diagnostic &error) const override;

private:
    SourceInput source;
    StoredEvaluationIndex index;
    std::shared_ptr<const EvaluationOutputRenderer> outputRenderer;
};

} // namespace multidocument::render
