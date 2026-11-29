#pragma once

#include <QString>

namespace multidocument {

class InternalPath
{
public:
    static bool validate(const QString &path, QString &error);

    // Receives an already URL-decoded path, without URL scheme, query or fragment.
    // Empty reference paths denote the source object, as for an anchor-only link.
    static bool resolve(
        const QString &sourcePath,
        const QString &referencePath,
        QString &resolvedPath,
        QString &error);

private:
    static bool validateCharacters(const QString &path, QString &error);
};

} // namespace multidocument
