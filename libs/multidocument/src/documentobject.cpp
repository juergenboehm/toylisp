#include "multidocument/documentobject.h"

namespace multidocument {

QString objectTypeName(ObjectType type)
{
    switch (type) {
    case ObjectType::Text:
        return QStringLiteral("text");
    case ObjectType::Html:
        return QStringLiteral("html");
    case ObjectType::Css:
        return QStringLiteral("css");
    case ObjectType::Image:
        return QStringLiteral("image");
    case ObjectType::Audio:
        return QStringLiteral("audio");
    case ObjectType::Binary:
        return QStringLiteral("binary");
    }

    return {};
}

bool objectTypeFromName(const QString &name, ObjectType &type)
{
    for (const auto candidate :
         {ObjectType::Text,
          ObjectType::Html,
          ObjectType::Css,
          ObjectType::Image,
          ObjectType::Audio,
          ObjectType::Binary}) {
        if (objectTypeName(candidate) == name) {
            type = candidate;
            return true;
        }
    }

    return false;
}

} // namespace multidocument
