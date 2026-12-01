#pragma once

#include "evaluationblocks_p.h"
#include "toylispsourceextension.h"

namespace multidocument::render {

class StoredEvaluationContent final : public SourceExtensionContent
{
public:
    StoredEvaluationContent(std::shared_ptr<const StoredEvaluation> value, bool standalone);

    bool render(QString &html, Diagnostic &error) const override;

    const StoredEvaluation &value() const;

    bool isStandalone() const;

private:
    std::shared_ptr<const StoredEvaluation> stored;
    bool standalone;
};

class ToyLispSourceReader final : public SourceExtensionReader
{
public:
    explicit ToyLispSourceReader(const SourceInput &source);

    SourceMatchStatus match(
        const SourceExtensionContext &context,
        SourceExtensionMatch &output,
        Diagnostic &error) const override;

private:
    SourceInput source;
    StoredEvaluationIndex index;
};

} // namespace multidocument::render
