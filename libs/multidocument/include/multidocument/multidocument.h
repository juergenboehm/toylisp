#pragma once

#include "manifest.h"
#include <QHash>

namespace multidocument {

class MULTIDOCUMENT_CORE_EXPORT MultiDocument
{
public:
    MultiDocument();

    const QString &id() const;

    const QString &mainObjectId() const;

    const QString &styleSheetObjectId() const;

    const QVector<DocumentObject> &objects() const;

    // Object pointers are valid only until the next mutation of this value model.
    const DocumentObject *object(const QString &objectId) const;

    const DocumentObject *objectAtPath(const QString &path) const;

    qint64 totalDataBytes() const;

    Manifest manifest() const;

    bool validate(QString &error) const;

    // Restores a complete candidate; output and inputs remain unchanged on failure.
    static bool fromManifest(
        const Manifest &manifest,
        const QHash<QString, QByteArray> &dataByPath,
        MultiDocument &document,
        QString &error);

    bool addObject(
        const QString &path,
        ObjectType type,
        const QByteArray &data,
        QString &objectId,
        QString &error);

    bool renameObject(const QString &objectId, const QString &path, QString &error);

    bool setMainObjectId(const QString &objectId, QString &error);

    bool setStyleSheetObjectId(const QString &objectId, QString &error);

private:
    QString documentId;
    QString mainId;
    QString styleSheetId;
    QVector<DocumentObject> documentObjects;
};

} // namespace multidocument
