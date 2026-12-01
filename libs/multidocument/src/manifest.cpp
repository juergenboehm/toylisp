#include "multidocument/manifest.h"

#include "multidocument/documentlimits.h"
#include "multidocument/internalpath.h"
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QStringList>
#include <QUuid>

namespace multidocument {
namespace {

bool validId(const QString &id)
{
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == id;
}

bool checkFields(const QJsonObject &object, const QStringList &fields, QString &error)
{
    for (const auto &field : fields) {
        if (!object.contains(field)) {
            error = QStringLiteral("Missing manifest field: %1.").arg(field);
            return false;
        }
    }
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!fields.contains(it.key())) {
            error = QStringLiteral("Unknown manifest field: %1.").arg(it.key());
            return false;
        }
    }

    return true;
}

bool readSelection(const QJsonValue &value, QString &selection, QString &error)
{
    if (value.isNull()) {
        selection.clear();
        return true;
    }
    if (!value.isString() || !validId(value.toString())) {
        error = QStringLiteral("Manifest selections must be null or a canonical non-null UUID.");
        return false;
    }

    selection = value.toString();
    return true;
}

} // namespace

bool Manifest::validate(QString &error) const
{
    error.clear();
    if (!validId(documentId)) {
        error = QStringLiteral("Invalid document UUID.");
        return false;
    }
    if (objects.size() > DocumentLimits::maxObjects) {
        error = QStringLiteral("MultiDocument object limit exceeded.");
        return false;
    }

    QHash<QString, ObjectType> typesById;
    QSet<QString> paths;
    for (const auto &object : objects) {
        if (!validId(object.id) || typesById.contains(object.id)) {
            error = QStringLiteral("Invalid or duplicate object UUID: %1.").arg(object.id);
            return false;
        }
        if (objectTypeName(object.type).isEmpty()) {
            error = QStringLiteral("Invalid object type for %1.").arg(object.path);
            return false;
        }
        if (!InternalPath::validate(object.path, error))
            return false;
        if (paths.contains(object.path)) {
            error = QStringLiteral("Duplicate object path: %1.").arg(object.path);
            return false;
        }
        typesById.insert(object.id, object.type);
        paths.insert(object.path);
    }

    for (const auto &path : paths) {
        auto parent = path;
        int separator;
        while ((separator = parent.lastIndexOf(QLatin1Char('/'))) >= 0) {
            parent.truncate(separator);
            if (paths.contains(parent)) {
                error = QStringLiteral("Object path is also used as a directory: %1.").arg(parent);
                return false;
            }
        }
    }

    if (!mainObjectId.isEmpty()
        && (!typesById.contains(mainObjectId)
            || (typesById.value(mainObjectId) != ObjectType::Text
                && typesById.value(mainObjectId) != ObjectType::Html))) {
        error = QStringLiteral("Main object must identify an existing text or HTML object.");
        return false;
    }
    if (!styleSheetObjectId.isEmpty()
        && (!typesById.contains(styleSheetObjectId)
            || typesById.value(styleSheetObjectId) != ObjectType::Css)) {
        error = QStringLiteral("Stylesheet must identify an existing CSS object.");
        return false;
    }

    return true;
}

bool Manifest::toJson(QByteArray &json, QString &error) const
{
    if (!validate(error))
        return false;

    QJsonArray entries;
    for (const auto &object : objects) {
        entries.append(
            QJsonObject{
                {QStringLiteral("id"), object.id},
                {QStringLiteral("path"), object.path},
                {QStringLiteral("type"), objectTypeName(object.type)}});
    }
    const QJsonObject root{
        {QStringLiteral("format"), QStringLiteral("toylisp-multidocument")},
        {QStringLiteral("version"), formatVersion},
        {QStringLiteral("documentId"), documentId},
        {QStringLiteral("mainObjectId"),
         mainObjectId.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(mainObjectId)},
        {QStringLiteral("styleSheetObjectId"),
         styleSheetObjectId.isEmpty() ? QJsonValue(QJsonValue::Null)
                                      : QJsonValue(styleSheetObjectId)},
        {QStringLiteral("objects"), entries}};
    const auto candidate = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (candidate.size() > DocumentLimits::maxManifestBytes) {
        error = QStringLiteral("Manifest byte limit exceeded.");
        return false;
    }

    json = candidate;
    return true;
}

bool Manifest::fromJson(const QByteArray &json, Manifest &manifest, QString &error)
{
    error.clear();
    if (json.size() > DocumentLimits::maxManifestBytes) {
        error = QStringLiteral("Manifest byte limit exceeded.");
        return false;
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        error = QStringLiteral("Invalid manifest JSON: %1.").arg(parseError.errorString());
        return false;
    }
    if (!document.isObject()) {
        error = QStringLiteral("Manifest root must be a JSON object.");
        return false;
    }
    const auto root = document.object();
    if (!checkFields(
            root,
            {QStringLiteral("format"),
             QStringLiteral("version"),
             QStringLiteral("documentId"),
             QStringLiteral("mainObjectId"),
             QStringLiteral("styleSheetObjectId"),
             QStringLiteral("objects")},
            error)) {
        return false;
    }
    if (root.value(QStringLiteral("format")) != QJsonValue(QStringLiteral("toylisp-multidocument"))
        || !root.value(QStringLiteral("version")).isDouble()
        || root.value(QStringLiteral("version")).toDouble() != formatVersion) {
        error = QStringLiteral("Unsupported MultiDocument format or version.");
        return false;
    }
    if (!root.value(QStringLiteral("documentId")).isString()
        || !root.value(QStringLiteral("objects")).isArray()) {
        error = QStringLiteral("Invalid manifest documentId or objects field.");
        return false;
    }

    Manifest candidate;
    candidate.documentId = root.value(QStringLiteral("documentId")).toString();
    if (!readSelection(root.value(QStringLiteral("mainObjectId")), candidate.mainObjectId, error)
        || !readSelection(
            root.value(QStringLiteral("styleSheetObjectId")), candidate.styleSheetObjectId, error)) {
        return false;
    }
    const auto entries = root.value(QStringLiteral("objects")).toArray();
    if (entries.size() > DocumentLimits::maxObjects) {
        error = QStringLiteral("MultiDocument object limit exceeded.");
        return false;
    }
    for (const auto &entry : entries) {
        if (!entry.isObject()) {
            error = QStringLiteral("Manifest objects must be JSON objects.");
            return false;
        }
        const auto object = entry.toObject();
        if (!checkFields(
                object,
                {QStringLiteral("id"), QStringLiteral("path"), QStringLiteral("type")},
                error)) {
            return false;
        }
        if (!object.value(QStringLiteral("id")).isString()
            || !object.value(QStringLiteral("path")).isString()
            || !object.value(QStringLiteral("type")).isString()) {
            error = QStringLiteral("Object id, path and type must be strings.");
            return false;
        }

        ObjectMetadata metadata;
        metadata.id = object.value(QStringLiteral("id")).toString();
        metadata.path = object.value(QStringLiteral("path")).toString();
        if (!objectTypeFromName(object.value(QStringLiteral("type")).toString(), metadata.type)) {
            error = QStringLiteral("Unknown manifest object type.");
            return false;
        }
        candidate.objects.append(metadata);
    }
    if (!candidate.validate(error))
        return false;

    manifest = candidate;
    return true;
}

} // namespace multidocument
