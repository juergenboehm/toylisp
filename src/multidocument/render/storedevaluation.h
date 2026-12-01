#pragma once

#include "multidocument/renderdata.h"

namespace multidocument::render {

// ToyLisp report data, deliberately outside the generic parser's node types.
struct StoredEvaluation
{
    QString input;
    QString output;
    QString evaluator;
    SourceSpan inputSource;
    SourceSpan outputSource;
};

} // namespace multidocument::render
