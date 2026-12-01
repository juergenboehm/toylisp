#pragma once

#include "candidatedocument_p.h"
#include "multidocument/multidocument.h"
#include "multidocument/renderdata.h"
#include "multidocument/renderprofile.h"
#include "multidocument/sourceparser.h"
#include "packageresources_p.h"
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

class MULTIDOCUMENT_RENDER_EXPORT Composer
{
public:
    // Transactional, detached single-source build. No mutation or evaluation.
    // Without a package snapshot this preview can have unresolved resources.
    static bool compose(
        const SourceInput &source,
        const std::optional<SourceInput> &styleSheet,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const RenderProfile &profile = {});

    // Expands/includes and validates package resources from an immutable snapshot.
    // Defaults to its selected main object. Failure preserves the previous output.
    static bool compose(
        const MultiDocument &snapshot,
        std::unique_ptr<RenderCandidate> &output,
        Diagnostic &error,
        const QString &objectId = {},
        const RenderProfile &profile = {});
};

} // namespace multidocument::render
