#include "multidocument/archivestore.h"

#include "archivestore_p.h"
#include "multidocument/documentlimits.h"
#include "multidocument/internalpath.h"
#include <algorithm>
#include <utility>
#include <QFile>
#include <QSet>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipnewinfo.h>
#include <quazip/unzip.h>

namespace multidocument {
namespace {

constexpr qint64 chunkSize = 64 * 1024;

bool checkCancellation(const CancellationCheck &cancelled, QString &error)
{
    if (cancelled && cancelled()) {
        error = QStringLiteral("Operation cancelled.");
        return false;
    }

    return true;
}

bool zipFailure(const QString &operation, int code, QString &error)
{
    error = QStringLiteral("%1 (ZIP error %2).").arg(operation).arg(code);
    return false;
}

bool writeBytes(
    QIODevice &device, const QByteArray &data, QString &error, const CancellationCheck &cancelled)
{
    qint64 offset = 0;
    while (offset < data.size()) {
        if (!checkCancellation(cancelled, error))
            return false;
        const auto count = std::min(chunkSize, qint64(data.size()) - offset);
        const auto written = device.write(data.constData() + offset, count);
        if (written <= 0 || written > count) {
            error = QStringLiteral("Could not write staged data: %1.").arg(device.errorString());
            return false;
        }
        offset += written;
    }

    return true;
}

bool readCurrentEntry(
    QuaZip &archive,
    const QString &name,
    quint64 expectedSize,
    QByteArray &data,
    QString &error,
    const CancellationCheck &cancelled)
{
    QuaZipFile entry(&archive);
    if (!entry.open(QIODevice::ReadOnly))
        return zipFailure(QStringLiteral("Could not open %1").arg(name), entry.getZipError(), error);

    QByteArray candidate;
    candidate.reserve(static_cast<int>(expectedSize));
    char buffer[chunkSize];
    while (true) {
        if (!checkCancellation(cancelled, error))
            return false;
        const auto remaining = qint64(expectedSize) - candidate.size();
        const auto count = entry.read(buffer, std::min(chunkSize, remaining + 1));
        if (count < 0)
            return zipFailure(
                QStringLiteral("Could not read %1").arg(name), entry.getZipError(), error);
        if (count == 0)
            break;
        if (count > remaining) {
            error = QStringLiteral("Entry exceeds its declared size: %1.").arg(name);
            return false;
        }
        candidate.append(buffer, static_cast<int>(count));
    }
    entry.close();
    if (entry.getZipError() != UNZ_OK)
        return zipFailure(QStringLiteral("Could not verify %1").arg(name), entry.getZipError(), error);
    if (quint64(candidate.size()) != expectedSize) {
        error = QStringLiteral("Entry size mismatch: %1.").arg(name);
        return false;
    }

    data = std::move(candidate);
    return true;
}

bool readIndex(
    QuaZip &archive,
    QHash<QString, ArchiveEntry> &files,
    QSet<QString> &directories,
    QString &error,
    const CancellationCheck &cancelled)
{
    unz_global_info64 global;
    const auto globalError = unzGetGlobalInfo64(archive.getUnzFile(), &global);
    if (globalError != UNZ_OK)
        return zipFailure(QStringLiteral("Could not read archive index"), globalError, error);
    if (global.number_entry
        > quint64(DocumentLimits::maxObjects + 1 + DocumentLimits::maxDirectoryEntries)) {
        error = QStringLiteral("Archive entry limit exceeded.");
        return false;
    }

    QSet<QString> names;
    quint64 payloadSize = 0;
    quint64 seen = 0;
    for (bool more = archive.goToFirstFile(); more; more = archive.goToNextFile()) {
        if (!checkCancellation(cancelled, error))
            return false;
        ++seen;
        if (seen > global.number_entry) {
            error = QStringLiteral("Inconsistent archive entry count.");
            return false;
        }

        unz_file_info64 info;
        auto code = unzGetCurrentFileInfo64(
            archive.getUnzFile(), &info, nullptr, 0, nullptr, 0, nullptr, 0);
        if (code != UNZ_OK)
            return zipFailure(QStringLiteral("Could not read entry metadata"), code, error);
        if (info.size_filename == 0 || info.size_filename > DocumentLimits::maxPathBytes + 1) {
            error = QStringLiteral("Invalid archive entry name length.");
            return false;
        }
        QByteArray rawName(static_cast<int>(info.size_filename), '\0');
        code = unzGetCurrentFileInfo64(
            archive.getUnzFile(),
            nullptr,
            rawName.data(),
            static_cast<uLong>(rawName.size()),
            nullptr,
            0,
            nullptr,
            0);
        if (code != UNZ_OK)
            return zipFailure(QStringLiteral("Could not read entry name"), code, error);
        const auto name = QString::fromUtf8(rawName);
        if (name.toUtf8() != rawName) {
            error = QStringLiteral("Archive entry names must be valid UTF-8.");
            return false;
        }
        const bool directory = name.endsWith(QLatin1Char('/'));
        const auto path = directory ? name.left(name.size() - 1) : name;
        if (path != QLatin1String("manifest.json") || directory) {
            if (!InternalPath::validate(path, error))
                return false;
        }
        if (names.contains(path)) {
            error = QStringLiteral("Duplicate archive path: %1.").arg(path);
            return false;
        }
        names.insert(path);

        const auto unixType = (info.external_fa >> 16) & 0170000;
        const bool unixOrigin = ((info.version >> 8) & 0xff) == 3;
        if ((unixOrigin && unixType != 0 && unixType != (directory ? 0040000 : 0100000))
            || (!directory && (info.external_fa & 0x10))) {
            error = QStringLiteral("Unsupported archive entry type: %1.").arg(name);
            return false;
        }
        if ((info.flag & (1 | 64)) || (info.compression_method != 0 && info.compression_method != 8)
            || info.disk_num_start != 0) {
            error = QStringLiteral("Unsupported encryption, compression or split entry: %1.")
                        .arg(name);
            return false;
        }
        if (info.compressed_size > quint64(archive.getIoDevice()->size())) {
            error = QStringLiteral("Invalid compressed entry size: %1.").arg(name);
            return false;
        }

        if (directory) {
            if (info.uncompressed_size != 0
                || directories.size() >= DocumentLimits::maxDirectoryEntries) {
                error = QStringLiteral("Invalid or excessive directory entries.");
                return false;
            }
            QByteArray empty;
            if (!readCurrentEntry(archive, name, 0, empty, error, cancelled))
                return false;
            directories.insert(path);
            continue;
        }

        const auto limit = path == QLatin1String("manifest.json") ? DocumentLimits::maxManifestBytes
                                                                  : DocumentLimits::maxObjectBytes;
        if (info.uncompressed_size > quint64(limit)
            || files.size() >= DocumentLimits::maxObjects + 1) {
            error = QStringLiteral("Archive object or manifest limit exceeded: %1.").arg(path);
            return false;
        }
        if (path != QLatin1String("manifest.json")) {
            if (info.uncompressed_size > quint64(DocumentLimits::maxTotalBytes) - payloadSize) {
                error = QStringLiteral("Archive total object byte limit exceeded.");
                return false;
            }
            payloadSize += info.uncompressed_size;
        }
        ArchiveEntry entry;
        entry.size = info.uncompressed_size;
        code = unzGetFilePos64(archive.getUnzFile(), &entry.position);
        if (code != UNZ_OK)
            return zipFailure(QStringLiteral("Could not index %1").arg(path), code, error);
        files.insert(path, entry);
    }
    if (archive.getZipError() != UNZ_OK || seen != global.number_entry)
        return zipFailure(
            QStringLiteral("Could not finish archive index"), archive.getZipError(), error);

    // Directory records carry no document data and must describe actual parents.
    auto remaining = directories;
    for (auto it = files.constBegin(); it != files.constEnd(); ++it) {
        auto parent = it.key();
        int separator;
        while ((separator = parent.lastIndexOf(QLatin1Char('/'))) >= 0) {
            parent.truncate(separator);
            remaining.remove(parent);
        }
    }
    if (!remaining.isEmpty()) {
        error = QStringLiteral("Unrepresented empty archive directory: %1.")
                    .arg(*remaining.constBegin());
        return false;
    }

    return true;
}

bool readNamedEntry(
    QuaZip &archive,
    const QString &path,
    const ArchiveEntry &entry,
    QByteArray &data,
    QString &error,
    const CancellationCheck &cancelled)
{
    // QuaZip's name lookup has a shorter limit than our canonical paths.
    // Keep its current-file state valid, then use the public minizip position API.
    if (!archive.goToFirstFile())
        return zipFailure(
            QStringLiteral("Could not locate %1").arg(path), archive.getZipError(), error);
    const auto code = unzGoToFilePos64(archive.getUnzFile(), &entry.position);
    if (code != UNZ_OK)
        return zipFailure(QStringLiteral("Could not locate %1").arg(path), code, error);

    return readCurrentEntry(archive, path, entry.size, data, error, cancelled);
}

bool readDocument(
    QuaZip &archive, MultiDocument &document, QString &error, const CancellationCheck &cancelled)
{
    QHash<QString, ArchiveEntry> files;
    QSet<QString> directories;
    if (!readIndex(archive, files, directories, error, cancelled))
        return false;
    if (!files.contains(QStringLiteral("manifest.json"))) {
        error = QStringLiteral("Archive has no MultiDocument manifest.json.");
        return false;
    }

    QByteArray json;
    if (!readNamedEntry(
            archive,
            QStringLiteral("manifest.json"),
            files.value(QStringLiteral("manifest.json")),
            json,
            error,
            cancelled)) {
        return false;
    }
    Manifest manifest;
    if (!Manifest::fromJson(json, manifest, error))
        return false;
    if (files.size() != manifest.objects.size() + 1) {
        error = QStringLiteral("Archive files do not match the manifest.");
        return false;
    }

    QHash<QString, QByteArray> dataByPath;
    for (const auto &metadata : manifest.objects) {
        if (!files.contains(metadata.path)) {
            error = QStringLiteral("Missing archive object: %1.").arg(metadata.path);
            return false;
        }
        QByteArray data;
        if (!readNamedEntry(
                archive, metadata.path, files.value(metadata.path), data, error, cancelled)) {
            return false;
        }
        dataByPath.insert(metadata.path, std::move(data));
    }

    return MultiDocument::fromManifest(manifest, dataByPath, document, error);
}

bool writeEntry(
    QuaZip &archive,
    const QString &path,
    const QByteArray &data,
    QString &error,
    const CancellationCheck &cancelled)
{
    if (!checkCancellation(cancelled, error))
        return false;
    QuaZipFile entry(&archive);
    QuaZipNewInfo info(path);
    if (!entry.open(QIODevice::WriteOnly, info))
        return zipFailure(QStringLiteral("Could not create %1").arg(path), entry.getZipError(), error);
    if (!writeBytes(entry, data, error, cancelled))
        return false;
    entry.close();
    if (entry.getZipError() != ZIP_OK)
        return zipFailure(QStringLiteral("Could not finish %1").arg(path), entry.getZipError(), error);

    return true;
}

} // namespace

ArchiveStore::ArchiveStore(AtomicOutputFactory outputFactory)
    : outputFactory(outputFactory ? std::move(outputFactory) : createAtomicOutput)
{}

bool ArchiveStore::load(
    const QString &path,
    MultiDocument &document,
    QString &error,
    const CancellationCheck &cancelled) const
{
    error.clear();
    if (!checkCancellation(cancelled, error))
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    const auto signature = file.peek(4);
    if (signature != QByteArray("PK\003\004", 4) && signature != QByteArray("PK\005\006", 4)) {
        error = QStringLiteral("Not a regular ZIP archive.");
        return false;
    }

    QuaZip archive(&file);
    archive.setAutoClose(false);
    archive.setFileNameCodec("UTF-8");
    if (!archive.open(QuaZip::mdUnzip))
        return zipFailure(QStringLiteral("Could not open archive"), archive.getZipError(), error);

    MultiDocument candidate;
    const bool complete = readDocument(archive, candidate, error, cancelled);
    archive.close();
    if (!complete)
        return false;
    if (archive.getZipError() != UNZ_OK)
        return zipFailure(QStringLiteral("Could not close archive"), archive.getZipError(), error);
    if (!checkCancellation(cancelled, error))
        return false;

    document = std::move(candidate);
    return true;
}

bool ArchiveStore::save(
    const QString &path,
    const MultiDocument &document,
    QString &error,
    const CancellationCheck &cancelled) const
{
    error.clear();
    const auto snapshot = document;
    if (!snapshot.validate(error) || !checkCancellation(cancelled, error))
        return false;
    QByteArray json;
    if (!snapshot.manifest().toJson(json, error))
        return false;
    auto output = outputFactory(path);
    if (!output) {
        error = QStringLiteral("Could not create an atomic output.");
        return false;
    }
    if (!output->open(error))
        return false;

    QuaZip archive(&output->device());
    archive.setAutoClose(false);
    archive.setUtf8Enabled(true);
    archive.setZip64Enabled(false);
    if (!archive.open(QuaZip::mdCreate)) {
        zipFailure(QStringLiteral("Could not create archive"), archive.getZipError(), error);
        output->cancel();
        return false;
    }

    bool complete = writeEntry(archive, QStringLiteral("manifest.json"), json, error, cancelled);
    for (const auto &object : snapshot.objects()) {
        if (!complete)
            break;
        complete = writeEntry(archive, object.metadata.path, object.data, error, cancelled);
    }
    archive.close();
    if (complete && archive.getZipError() != ZIP_OK)
        complete
            = zipFailure(QStringLiteral("Could not finalize archive"), archive.getZipError(), error);
    if (!complete || !checkCancellation(cancelled, error)) {
        output->cancel();
        return false;
    }
    if (!output->commit(error)) {
        output->cancel();
        return false;
    }

    return true;
}

bool ArchiveStore::exportObject(
    const QString &path,
    const MultiDocument &document,
    const QString &objectId,
    QString &error,
    const CancellationCheck &cancelled) const
{
    error.clear();
    const auto snapshot = document;
    if (!snapshot.validate(error) || !checkCancellation(cancelled, error))
        return false;
    const auto *object = snapshot.object(objectId);
    if (!object) {
        error = QStringLiteral("Unknown object UUID: %1.").arg(objectId);
        return false;
    }
    auto output = outputFactory(path);
    if (!output) {
        error = QStringLiteral("Could not create an atomic output.");
        return false;
    }
    if (!output->open(error))
        return false;
    if (!writeBytes(output->device(), object->data, error, cancelled)
        || !checkCancellation(cancelled, error)) {
        output->cancel();
        return false;
    }
    if (!output->commit(error)) {
        output->cancel();
        return false;
    }

    return true;
}

} // namespace multidocument
