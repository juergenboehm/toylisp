#pragma once

#include "atomicoutput.h"
#include "multidocument.h"

namespace multidocument {

// Optional synchronous poll, checked between chunks and before publishing/commit.
using CancellationCheck = std::function<bool()>;

// Failed loads preserve the output model. Save/export never mutate the model;
// an uncommitted staging file never replaces its destination.
class MULTIDOCUMENT_ARCHIVE_EXPORT ArchiveStore
{
public:
    explicit ArchiveStore(AtomicOutputFactory outputFactory = {});

    bool load(
        const QString &path,
        MultiDocument &document,
        QString &error,
        const CancellationCheck &cancelled = {}) const;

    bool save(
        const QString &path,
        const MultiDocument &document,
        QString &error,
        const CancellationCheck &cancelled = {}) const;

    bool exportObject(
        const QString &path,
        const MultiDocument &document,
        const QString &objectId,
        QString &error,
        const CancellationCheck &cancelled = {}) const;

private:
    AtomicOutputFactory outputFactory;
};

} // namespace multidocument
