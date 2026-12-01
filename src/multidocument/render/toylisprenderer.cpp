#include "toylisprenderer_p.h"
#include "toylispsourceextension.h"

namespace multidocument::render {

ToyLispRenderResult::ToyLispRenderResult(std::unique_ptr<RenderCandidate> candidate)
    : candidate(std::move(candidate))
{}

QTextDocument *ToyLispRenderResult::document() const
{
    return candidate->document.get();
}

const QString &ToyLispRenderResult::html() const
{
    return candidate->html;
}

const QVector<SourceMapping> &ToyLispRenderResult::sourceMappings() const
{
    return candidate->mappings;
}

const QVector<PackageReference> &ToyLispRenderResult::references() const
{
    return candidate->references;
}

bool ToyLispRenderResult::isPackageValidated() const
{
    return candidate->packageValidated;
}

std::unique_ptr<RenderResult> ToyLispRenderer::build(
    const RenderRequest &request, Diagnostic &error) const
{
    std::unique_ptr<RenderCandidate> candidate;
    if (!Composer::compose(
            request.snapshot, candidate, error, request.objectId, toyLispSourceExtensions()))
        return {};
    return std::make_unique<ToyLispRenderResult>(std::move(candidate));
}

} // namespace multidocument::render
