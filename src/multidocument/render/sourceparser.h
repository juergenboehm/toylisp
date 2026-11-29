#pragma once

#include "source.h"

namespace multidocument::render {

class SourceParser
{
public:
    // Transactional. Ordinary HTML is not validated; only our own syntax is.
    static bool parse(const SourceInput &input, ParsedSource &output, Diagnostic &error);
};

} // namespace multidocument::render
