#pragma once

#include <QByteArray>
#include <QString>

namespace multidocument {

enum class ObjectType { Text, Html, Css, Image, Audio, Binary };

struct ObjectMetadata
{
    QString id;
    QString path;
    ObjectType type = ObjectType::Binary;
};

struct DocumentObject
{
    ObjectMetadata metadata;
    QByteArray data;
};

QString objectTypeName(ObjectType type);

bool objectTypeFromName(const QString &name, ObjectType &type);

} // namespace multidocument
