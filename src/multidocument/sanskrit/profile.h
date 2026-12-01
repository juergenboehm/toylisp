#pragma once

#include "multidocument/multidocument.h"
#include "multidocument/renderprofile.h"

namespace toylisp {

// Explicit ToyLisp/Sanskrit policy; never applied when loading an existing archive.
class SanskritProfile
{
public:
    static multidocument::DocumentTemplate documentTemplate();

    static multidocument::MultiDocument newDocument();

    static multidocument::render::RenderProfile rendering();
};

} // namespace toylisp
