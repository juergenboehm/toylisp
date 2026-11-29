#include "displaystate.h"

#include "multidocument/documentlimits.h"
#include <cmath>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QSettings>
#include <QUuid>

using namespace multidocument;

QString DisplayPageState::key() const
{
    return QString::number(int(kind))
           + (kind == DisplayKind::Files || kind == DisplayKind::Overall ? QString()
                                                                         : "/" + objectId);
}

QString DisplayStateStore::canonicalPath(const QString &path)
{
    const QFileInfo file(path);
    const auto canonical = file.canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(file.absoluteFilePath()) : canonical;
}

QString DisplayStateStore::settingsKey(const QString &archivePath, const QString &documentId)
{
    const auto identity = canonicalPath(archivePath).toUtf8() + '\0' + documentId.toUtf8();
    return "multidocument/displayStateV1/"
           + QString::fromLatin1(
               QCryptographicHash::hash(identity, QCryptographicHash::Sha256).toHex());
}

QString DisplayStateStore::kindName(DisplayKind kind)
{
    switch (kind) {
    case DisplayKind::Files:
        return "files";
    case DisplayKind::Editor:
        return "editor";
    case DisplayKind::Overall:
        return "overall";
    case DisplayKind::Content:
        return "content";
    case DisplayKind::Image:
        return "image";
    }
    return {};
}

int DisplayStateStore::integer(const QJsonValue &value, int minimum)
{
    const auto number = value.toDouble();
    if (!value.isDouble() || !std::isfinite(number) || std::floor(number) != number)
        return 0;
    return int(qBound(double(minimum), number, double(DocumentLimits::maxObjectBytes)));
}

qreal DisplayStateStore::pointSize(const QJsonValue &value)
{
    const auto size = value.toDouble(12.0);
    return std::isfinite(size) ? qBound(1.0, size, 96.0) : 12.0;
}

bool DisplayStateStore::readPage(const QJsonObject &object, DisplayPageState &page)
{
    bool known = false;
    for (const auto kind :
         {DisplayKind::Files,
          DisplayKind::Editor,
          DisplayKind::Overall,
          DisplayKind::Content,
          DisplayKind::Image}) {
        if (object.value("kind").toString() == kindName(kind)) {
            page.kind = kind;
            known = true;
        }
    }
    if (!known || !objectTypeFromName(object.value("type").toString(), page.type))
        return false;
    page.objectId = object.value("objectId").toString();
    if (page.objectId.isEmpty()) {
        if (page.kind != DisplayKind::Files)
            return false;
    } else if (
        QUuid(page.objectId).isNull()
        || QUuid(page.objectId).toString(QUuid::WithoutBraces) != page.objectId)
        return false;
    const auto position = object.value("position").toObject();
    page.position.valid = !position.isEmpty();
    page.position.cursor = integer(position.value("cursor"));
    page.position.anchor = integer(position.value("anchor"));
    page.position.top = integer(position.value("top"));
    page.position.topOffset = integer(position.value("topOffset"), -1024 * 1024);
    page.position.scroll = {integer(position.value("x")), integer(position.value("y"))};
    page.position.font.setPointSizeF(pointSize(position.value("pointSize")));
    page.wrap = object.value("wrap").toBool();
    return true;
}

QJsonObject DisplayStateStore::writePage(const DisplayPageState &page)
{
    const auto &position = page.position;
    QJsonObject object{
        {"kind", kindName(page.kind)},
        {"objectId", page.objectId},
        {"type", objectTypeName(page.type)},
        {"wrap", page.wrap}};
    if (position.valid)
        object["position"] = QJsonObject{
            {"cursor", position.cursor},
            {"anchor", position.anchor},
            {"top", position.top},
            {"topOffset", position.topOffset},
            {"x", position.scroll.x()},
            {"y", position.scroll.y()},
            {"pointSize", position.font.pointSizeF() > 0 ? position.font.pointSizeF() : 12.0}};
    return object;
}

std::optional<DisplayState> DisplayStateStore::load(
    const QString &archivePath, const QString &documentId)
{
    if (archivePath.isEmpty())
        return {};
    const auto data
        = QSettings("ToyLisp", "ToyLisp").value(settingsKey(archivePath, documentId)).toByteArray();
    if (data.size() > 4 * 1024 * 1024)
        return {};
    const auto document = QJsonDocument::fromJson(data);
    const auto root = document.object();
    if (!document.isObject() || root.value("version") != QJsonValue(1)
        || root.value("archive").toString() != canonicalPath(archivePath)
        || root.value("documentId").toString() != documentId || !root.value("pages").isArray())
        return {};
    const auto pages = root.value("pages").toArray();
    if (pages.size() > 2 * DocumentLimits::maxObjects + 2)
        return {};
    DisplayState state;
    QSet<QString> seen;
    const int active = root.value("active").toInt(-1);
    for (int i = 0; i < pages.size(); ++i) {
        DisplayPageState page;
        if (!pages[i].isObject() || !readPage(pages[i].toObject(), page)
            || seen.contains(page.key()))
            continue;
        seen.insert(page.key());
        if (i == active)
            state.active = state.pages.size();
        state.pages.append(std::move(page));
    }
    return state;
}

bool DisplayStateStore::save(
    const QString &archivePath, const QString &documentId, const DisplayState &state, QString &error)
{
    error.clear();
    if (archivePath.isEmpty())
        return true;
    QJsonArray pages;
    for (const auto &page : state.pages)
        pages.append(writePage(page));
    const auto data = QJsonDocument(
                          QJsonObject{
                              {"version", 1},
                              {"archive", canonicalPath(archivePath)},
                              {"documentId", documentId},
                              {"active", state.active},
                              {"pages", pages}})
                          .toJson(QJsonDocument::Compact);
    if (state.pages.size() > 2 * DocumentLimits::maxObjects + 2 || data.size() > 4 * 1024 * 1024) {
        error = "Local display state exceeds its metadata limit.";
        return false;
    }
    QSettings settings("ToyLisp", "ToyLisp");
    settings.setValue(settingsKey(archivePath, documentId), data);
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        error = "Cannot save local display settings.";
        return false;
    }
    return true;
}
