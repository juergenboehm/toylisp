#pragma once

#include "candidatedocument.h"
#include "multidocument/multidocument.h"
#include "packageresources.h"
#include "references.h"
#include "sourceparser.h"
#include <memory>
#include <optional>

namespace multidocument::render {

struct RenderCandidate
{
    QString html;
    QVector<SourceMapping> mappings;
    std::unique_ptr<CandidateDocument> document;
    std::shared_ptr<const PackageResources> resources;
    QVector<PackageReference> references;
    bool packageValidated = false;
};

class Composer
{
public:
    // Transactional, detached single-source build. No mutation or evaluation.
    // Without a package snapshot this preview can have unresolved resources.
    static bool compose(
        const SourceInput &source,
        const std::optional<SourceInput> &styleSheet,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const QString &baseStyleSheet = {},
        const SourceExtensions &extensions = {});

    // Expands/includes and validates package resources from an immutable snapshot.
    // Defaults to its selected main object. Failure preserves the previous output.
    static bool compose(
        const MultiDocument &snapshot,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const QString &objectId = {},
        const SourceExtensions &extensions = {});
};

} // namespace multidocument::render
