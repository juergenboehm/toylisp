#include "multidocument/internalpath.h"

#include "multidocument/documentlimits.h"
#include <QStringList>

namespace multidocument {

bool InternalPath::validateCharacters(const QString &path, QString &error)
{
    error.clear();
    const auto utf8 = path.toUtf8();
    if (utf8.size() > DocumentLimits::maxPathBytes) {
        error = QStringLiteral("Internal path exceeds the UTF-8 byte limit.");
        return false;
    }
    if (QString::fromUtf8(utf8) != path) {
        error = QStringLiteral("Internal path contains invalid Unicode.");
        return false;
    }
    if (path.startsWith(QLatin1Char('/')) || path.contains(QLatin1Char('\\'))
        || path.contains(QLatin1Char(':'))) {
        error = QStringLiteral("Internal paths must be relative and use '/' separators.");
        return false;
    }
    for (const auto character : path) {
        if (character.category() == QChar::Other_Control) {
            error = QStringLiteral("Internal paths must not contain control characters.");
            return false;
        }
    }

    return true;
}

bool InternalPath::validate(const QString &path, QString &error)
{
    if (!validateCharacters(path, error))
        return false;

    const auto parts = path.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    for (const auto &part : parts) {
        if (part.isEmpty() || part == QLatin1String(".") || part == QLatin1String("..")) {
            error = QStringLiteral("Object paths must be nonempty and canonical.");
            return false;
        }
    }
    if (parts.first() == QLatin1String("manifest.json")) {
        error = QStringLiteral("The root manifest.json path is reserved.");
        return false;
    }

    return true;
}

bool InternalPath::resolve(
    const QString &sourcePath, const QString &referencePath, QString &resolvedPath, QString &error)
{
    if (!validate(sourcePath, error) || !validateCharacters(referencePath, error))
        return false;

    if (referencePath.isEmpty()) {
        resolvedPath = sourcePath;
        return true;
    }

    auto parts = sourcePath.split(QLatin1Char('/'));
    parts.removeLast();
    for (const auto &part : referencePath.split(QLatin1Char('/'), Qt::KeepEmptyParts)) {
        if (part.isEmpty()) {
            error = QStringLiteral("Reference paths must not contain empty components.");
            return false;
        }
        if (part == QLatin1String(".")) {
            continue;
        }
        if (part == QLatin1String("..")) {
            if (parts.isEmpty()) {
                error = QStringLiteral("Reference leaves the MultiDocument.");
                return false;
            }
            parts.removeLast();
        } else {
            parts.append(part);
        }
    }

    const auto candidate = parts.join(QLatin1Char('/'));
    if (!validate(candidate, error))
        return false;

    resolvedPath = candidate;
    return true;
}

} // namespace multidocument
