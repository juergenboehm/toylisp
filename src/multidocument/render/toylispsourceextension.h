#pragma once

#include "evaluationoutputrenderer.h"
#include "multidocument/sourceextension.h"

namespace multidocument::render {

// Opt-in application syntax: saved evaluation blocks. Output formatting is optional.
class ToyLispSourceExtension final : public SourceExtension
{
public:
    explicit ToyLispSourceExtension(
        std::shared_ptr<const EvaluationOutputRenderer> outputRenderer = {});

    std::unique_ptr<SourceExtensionReader> prepare(
        const SourceInput &source, Diagnostic &error) const override;

    QString styleSheet() const override;

private:
    std::shared_ptr<const EvaluationOutputRenderer> outputRenderer;
};

SourceExtensions toyLispSourceExtensions();

} // namespace multidocument::render
