#include "multidocument/renderer.h"

namespace multidocument::render {

RenderResult::~RenderResult() = default;

Renderer::~Renderer() = default;

bool Renderer::render(
    const RenderRequest &request, std::unique_ptr<RenderResult> &output, Diagnostic &error) const
{
    error = {};
    auto next = build(request, error);
    if (!error.message.isEmpty())
        return false;
    if (!next || !next->document() || next->document()->parent() || !next->isPackageValidated()) {
        const auto id = request.objectId.isEmpty() ? request.snapshot.mainObjectId()
                                                   : request.objectId;
        const auto *object = request.snapshot.object(id);
        error
            = {{object ? object->metadata.path : QString()},
               "The renderer did not produce a detached, package-validated document."};
        return false;
    }
    output = std::move(next);
    return true;
}

} // namespace multidocument::render
