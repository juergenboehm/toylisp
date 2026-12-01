#pragma once

#include "multidocument/renderer.h"

namespace multidocument::render {

// Current text/HTML/include/evaluation pipeline. Its application syntax and
// Sanskrit formatting are separated in the following extraction stages.
class ToyLispRenderer : public Renderer
{
protected:
    std::unique_ptr<RenderResult> build(
        const RenderRequest &request, Diagnostic &error) const override;
};

} // namespace multidocument::render
