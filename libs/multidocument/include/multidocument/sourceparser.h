#pragma once

#include "source.h"

namespace multidocument::render {

class MULTIDOCUMENT_RENDER_EXPORT SourceParser
{
public:
    // Transactional, context-aware source scan. No application syntax by default.
    // The first matching extension wins; invalid ranges fail without publication.
    static bool parse(
        const SourceInput &input,
        ParsedSource &output,
        Diagnostic &error,
        const SourceExtensions &extensions = {});

    // Generated HTML is inspected without activating own tags or extensions.
    static bool parseHtmlFragment(const SourceInput &input, ParsedSource &output, Diagnostic &error);
};

} // namespace multidocument::render
