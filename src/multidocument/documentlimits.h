#pragma once

#include <QtGlobal>

namespace multidocument {

struct DocumentLimits
{
    static constexpr qint64 maxManifestBytes = 1024 * 1024;
    static constexpr int maxObjects = 4096;
    static constexpr int maxDirectoryEntries = 4096;
    static constexpr int maxPathBytes = 1024;
    static constexpr qint64 maxObjectBytes = 64 * 1024 * 1024;
    static constexpr qint64 maxTotalBytes = 256 * 1024 * 1024;
};

} // namespace multidocument
