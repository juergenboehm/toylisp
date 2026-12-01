#include "multidocument/sourceextension.h"

namespace multidocument::render {

SourceExtensionContent::~SourceExtensionContent() = default;

SourceExtensionReader::~SourceExtensionReader() = default;

SourceExtension::~SourceExtension() = default;

QString SourceExtension::styleSheet() const
{
    return {};
}

} // namespace multidocument::render
