#pragma once

#include "multidocument/localstatestorage.h"
#include "multidocument/widgets_export.h"

#include "multidocument/documentobject.h"
#include "navigation_p.h"
#include <optional>
#include <QJsonObject>
#include <QVector>

namespace multidocument::detail {

enum class DisplayKind { Files, Editor, Overall, Content, Image };

struct DisplayPageState
{
    DisplayKind kind = DisplayKind::Files;
    QString objectId;
    multidocument::ObjectType type = multidocument::ObjectType::Binary;
    NavigationPosition position;
    bool wrap = false;

    QString key() const;
};

struct DisplayState
{
    QVector<DisplayPageState> pages;
    int active = -1;
};

// Versioned local metadata only. No source, rendered content or job state.
class MULTIDOCUMENT_WIDGETS_EXPORT DisplayStateStore
{
public:
    static QString settingsKey(const QString &archivePath, const QString &documentId);

    static std::optional<DisplayState> load(
        const QString &archivePath, const QString &documentId, const LocalStateStorage &storage);

    static bool save(
        const QString &archivePath,
        const QString &documentId,
        const DisplayState &state,
        QString &error,
        LocalStateStorage &storage);

private:
    static QString canonicalPath(const QString &path);

    static QString kindName(DisplayKind kind);

    static bool readPage(const QJsonObject &object, DisplayPageState &page);

    static QJsonObject writePage(const DisplayPageState &page);

    static int integer(const QJsonValue &value, int minimum = 0);

    static qreal pointSize(const QJsonValue &value);
};

} // namespace multidocument::detail
