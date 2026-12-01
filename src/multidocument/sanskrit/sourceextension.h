#pragma once

#include "multidocument/sourceextension.h"

namespace toylisp {

class SanskritSourceExtension final : public multidocument::render::SourceExtension
{
public:
    std::unique_ptr<multidocument::render::SourceExtensionReader> prepare(
        const multidocument::render::SourceInput &source,
        multidocument::render::Diagnostic &error) const override;
};

} // namespace toylisp
