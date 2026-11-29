#pragma once

#include "candidatedocument.h"
#include "multidocument/multidocument.h"
#include "sourceparser.h"
#include <memory>
#include <optional>

namespace multidocument::render {

struct RenderCandidate
{
    QString html;
    QVector<SourceMapping> mappings;
    std::unique_ptr<CandidateDocument> document;
};

class Composer
{
public:
    // Transactional, detached single-source build. No mutation or evaluation.
    // A successful M07 candidate may still have unresolved resources (M08).
    static bool compose(
        const SourceInput &source,
        const std::optional<SourceInput> &styleSheet,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const QString &baseStyleSheet = {});

    // Takes an immutable session snapshot; defaults to its selected main object.
    static bool compose(
        const MultiDocument &snapshot,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const QString &objectId = {});
};

} // namespace multidocument::render
