#pragma once

#include <QtGlobal>
#include <quazip/unzip.h>

namespace multidocument {

struct ArchiveEntry
{
    quint64 size = 0;
    unz64_file_pos position{};
};

} // namespace multidocument
