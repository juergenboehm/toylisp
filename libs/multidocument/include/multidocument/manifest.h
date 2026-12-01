#pragma once

#include "documentobject.h"
#include <QVector>

namespace multidocument {

struct MULTIDOCUMENT_CORE_EXPORT Manifest
{
    static constexpr int formatVersion = 1;

    QString documentId;
    QString mainObjectId;
    QString styleSheetObjectId;
    QVector<ObjectMetadata> objects;

    bool validate(QString &error) const;

    // Both operations leave their output argument unchanged on failure.
    bool toJson(QByteArray &json, QString &error) const;

    static bool fromJson(const QByteArray &json, Manifest &manifest, QString &error);
};

} // namespace multidocument
