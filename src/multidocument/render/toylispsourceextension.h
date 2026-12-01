#pragma once

#include "multidocument/sourceextension.h"

namespace multidocument::render {

// Opt-in application syntax: saved evaluation blocks and current verse reports.
class ToyLispSourceExtension final : public SourceExtension
{
public:
    std::unique_ptr<SourceExtensionReader> prepare(
        const SourceInput &source, Diagnostic &error) const override;

    QString styleSheet() const override;
};

SourceExtensions toyLispSourceExtensions();

} // namespace multidocument::render
