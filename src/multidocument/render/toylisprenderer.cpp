#include "toylisprenderer.h"
#include "multidocument/sanskrit/profile.h"

namespace multidocument::render {

ToyLispRenderer::ToyLispRenderer()
    : HtmlRenderer(toylisp::SanskritProfile::rendering())
{}

} // namespace multidocument::render
