#pragma once

#include "multidocument/core_export.h"
#include <QByteArray>
#include <QString>

namespace multidocument {

enum class ObjectType { Text, Html, Css, Image, Audio, Binary };

struct MULTIDOCUMENT_CORE_EXPORT ObjectMetadata
{
    QString id;
    QString path;
    ObjectType type = ObjectType::Binary;
};

// Bytes without an identity, used for imports and new-document templates.
struct MULTIDOCUMENT_CORE_EXPORT ObjectInput
{
    QString path;
    ObjectType type = ObjectType::Binary;
    QByteArray data;
};

struct MULTIDOCUMENT_CORE_EXPORT DocumentObject
{
    ObjectMetadata metadata;
    QByteArray data;
};

MULTIDOCUMENT_CORE_EXPORT QString objectTypeName(ObjectType type);

MULTIDOCUMENT_CORE_EXPORT bool objectTypeFromName(const QString &name, ObjectType &type);

} // namespace multidocument
