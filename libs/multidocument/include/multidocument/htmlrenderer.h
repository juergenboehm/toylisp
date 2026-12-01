#pragma once

#include "multidocument/renderer.h"
#include "multidocument/renderprofile.h"

namespace multidocument::render {

// General text/HTML/package pipeline, with explicit optional application policy.
class MULTIDOCUMENT_RENDER_EXPORT HtmlRenderer : public Renderer
{
public:
    explicit HtmlRenderer(RenderProfile profile = {});

protected:
    std::unique_ptr<RenderResult> build(
        const RenderRequest &request, Diagnostic &error) const override;

private:
    RenderProfile profile;
};

} // namespace multidocument::render
