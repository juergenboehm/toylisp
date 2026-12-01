#include "htmlrenderer_p.h"

namespace multidocument::render {

HtmlRenderResult::HtmlRenderResult(std::unique_ptr<RenderCandidate> candidate)
    : candidate(std::move(candidate))
{}

QTextDocument *HtmlRenderResult::document() const
{
    return candidate->document.get();
}

const QString &HtmlRenderResult::html() const
{
    return candidate->html;
}

const QVector<SourceMapping> &HtmlRenderResult::sourceMappings() const
{
    return candidate->mappings;
}

const QVector<PackageReference> &HtmlRenderResult::references() const
{
    return candidate->references;
}

bool HtmlRenderResult::isPackageValidated() const
{
    return candidate->packageValidated;
}

HtmlRenderer::HtmlRenderer(RenderProfile profile)
    : profile(std::move(profile))
{}

std::unique_ptr<RenderResult> HtmlRenderer::build(
    const RenderRequest &request, Diagnostic &error) const
{
    std::unique_ptr<RenderCandidate> candidate;
    if (!Composer::compose(request.snapshot, candidate, error, request.objectId, profile))
        return {};
    return std::make_unique<HtmlRenderResult>(std::move(candidate));
}

} // namespace multidocument::render
