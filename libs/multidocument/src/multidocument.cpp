#include "multidocument/multidocument.h"

#include "multidocument/documentlimits.h"
#include <utility>
#include <QUuid>

namespace multidocument {
namespace {

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

MultiDocument::MultiDocument()
    : documentId(newId())
    , mainId(newId())
    , styleSheetId(newId())
{
    const auto initial = plainTextTemplate();
    documentObjects.append({{mainId, initial.mainPath, ObjectType::Text}, initial.objects[0].data});
    documentObjects.append(
        {{styleSheetId, initial.styleSheetPath, ObjectType::Css}, initial.objects[1].data});
}

DocumentTemplate MultiDocument::plainTextTemplate()
{
    return {
        {{"main.txt", ObjectType::Text, {}},
         {"style.css",
          ObjectType::Css,
          "body { font-family: sans-serif; }\n"
          "p { margin-top: 6px; margin-bottom: 6px; }\n"}},
        "main.txt",
        "style.css"};
}

bool MultiDocument::create(const DocumentTemplate &initial, MultiDocument &output, QString &error)
{
    error.clear();
    Manifest manifest;
    manifest.documentId = newId();
    QHash<QString, QByteArray> data;
    for (const auto &input : initial.objects) {
        const auto id = newId();
        manifest.objects.append({id, input.path, input.type});
        data.insert(input.path, input.data);
        if (input.path == initial.mainPath)
            manifest.mainObjectId = id;
        if (input.path == initial.styleSheetPath)
            manifest.styleSheetObjectId = id;
    }
    if ((!initial.mainPath.isEmpty() && manifest.mainObjectId.isEmpty())
        || (!initial.styleSheetPath.isEmpty() && manifest.styleSheetObjectId.isEmpty())) {
        error = "A template's selected main document or stylesheet is missing.";
        return false;
    }
    return fromManifest(manifest, data, output, error);
}

const QString &MultiDocument::id() const
{
    return documentId;
}

const QString &MultiDocument::mainObjectId() const
{
    return mainId;
}

const QString &MultiDocument::styleSheetObjectId() const
{
    return styleSheetId;
}

const QVector<DocumentObject> &MultiDocument::objects() const
{
    return documentObjects;
}

const DocumentObject *MultiDocument::object(const QString &objectId) const
{
    for (const auto &entry : documentObjects) {
        if (entry.metadata.id == objectId)
            return &entry;
    }

    return nullptr;
}

const DocumentObject *MultiDocument::objectAtPath(const QString &path) const
{
    for (const auto &entry : documentObjects) {
        if (entry.metadata.path == path)
            return &entry;
    }

    return nullptr;
}

qint64 MultiDocument::totalDataBytes() const
{
    qint64 total = 0;
    for (const auto &entry : documentObjects)
        total += entry.data.size();

    return total;
}

Manifest MultiDocument::manifest() const
{
    Manifest result;
    result.documentId = documentId;
    result.mainObjectId = mainId;
    result.styleSheetObjectId = styleSheetId;
    result.objects.reserve(documentObjects.size());
    for (const auto &entry : documentObjects)
        result.objects.append(entry.metadata);

    return result;
}

bool MultiDocument::validate(QString &error) const
{
    QByteArray json;
    if (!manifest().toJson(json, error))
        return false;

    qint64 total = 0;
    for (const auto &entry : documentObjects) {
        if (entry.data.size() > DocumentLimits::maxObjectBytes) {
            error = QStringLiteral("Object byte limit exceeded: %1.").arg(entry.metadata.path);
            return false;
        }
        if (entry.data.size() > DocumentLimits::maxTotalBytes - total) {
            error = QStringLiteral("MultiDocument total byte limit exceeded.");
            return false;
        }
        total += entry.data.size();
    }

    return true;
}

bool MultiDocument::addObject(
    const QString &path, ObjectType type, const QByteArray &data, QString &objectId, QString &error)
{
    auto candidate = *this;
    const auto addedId = newId();
    candidate.documentObjects.append(DocumentObject{{addedId, path, type}, data});
    if (!candidate.validate(error))
        return false;

    *this = std::move(candidate);
    objectId = addedId;
    return true;
}

bool MultiDocument::fromManifest(
    const Manifest &manifest,
    const QHash<QString, QByteArray> &dataByPath,
    MultiDocument &document,
    QString &error)
{
    QByteArray json;
    if (!manifest.toJson(json, error))
        return false;
    if (dataByPath.size() != manifest.objects.size()) {
        error = QStringLiteral("Object data does not match the manifest.");
        return false;
    }

    MultiDocument candidate;
    candidate.documentId = manifest.documentId;
    candidate.mainId = manifest.mainObjectId;
    candidate.styleSheetId = manifest.styleSheetObjectId;
    candidate.documentObjects.clear();
    candidate.documentObjects.reserve(manifest.objects.size());
    for (const auto &metadata : manifest.objects) {
        const auto data = dataByPath.constFind(metadata.path);
        if (data == dataByPath.constEnd()) {
            error = QStringLiteral("Missing object data: %1.").arg(metadata.path);
            return false;
        }
        candidate.documentObjects.append(DocumentObject{metadata, data.value()});
    }
    if (!candidate.validate(error))
        return false;

    document = std::move(candidate);
    return true;
}

bool MultiDocument::renameObject(const QString &objectId, const QString &path, QString &error)
{
    auto candidate = *this;
    bool found = false;
    for (auto &entry : candidate.documentObjects) {
        if (entry.metadata.id == objectId) {
            entry.metadata.path = path;
            found = true;
            break;
        }
    }
    if (!found) {
        error = QStringLiteral("Unknown object UUID: %1.").arg(objectId);
        return false;
    }
    if (!candidate.validate(error))
        return false;

    *this = std::move(candidate);
    return true;
}

bool MultiDocument::setMainObjectId(const QString &objectId, QString &error)
{
    auto candidate = *this;
    candidate.mainId = objectId;
    if (!candidate.validate(error))
        return false;

    *this = std::move(candidate);
    return true;
}

bool MultiDocument::setStyleSheetObjectId(const QString &objectId, QString &error)
{
    auto candidate = *this;
    candidate.styleSheetId = objectId;
    if (!candidate.validate(error))
        return false;

    *this = std::move(candidate);
    return true;
}

} // namespace multidocument
