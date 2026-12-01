#pragma once

#include "evaluationoutputrenderer.h"
#include "storedevaluation.h"

namespace multidocument::render {

class StoredEvaluationRenderer
{
public:
    static QString render(
        const StoredEvaluation &evaluation,
        const EvaluationOutputRenderer *outputRenderer = nullptr);

    static QString styleSheet();

private:
    static QString literal(QString text, const QString &classes);
};

} // namespace multidocument::render
