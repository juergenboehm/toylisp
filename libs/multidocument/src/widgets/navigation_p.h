#pragma once

#include "multidocument/widgets_export.h"

#include <functional>
#include <QFont>
#include <QPoint>
#include <QString>
#include <QUrl>

namespace multidocument::detail {

enum class NavigationKind { Overall, Content, Image, Files };

struct MULTIDOCUMENT_WIDGETS_EXPORT NavigationTarget
{
    NavigationKind kind = NavigationKind::Overall;
    QString objectId;
    QString path;
    QString fragment;

    bool operator==(const NavigationTarget &other) const;
};

struct NavigationPosition
{
    bool valid = false;
    int cursor = 0;
    int anchor = 0;
    int top = 0;
    int topOffset = 0;
    QPoint scroll;
    QFont font;
};

struct NavigationEntry
{
    NavigationTarget target;
    NavigationPosition position;
};

} // namespace multidocument::detail
