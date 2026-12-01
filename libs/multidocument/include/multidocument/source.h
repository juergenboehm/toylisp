#pragma once

#include "documentobject.h"
#include "sourceextension.h"
#include <QMap>

namespace multidocument::render {

struct MULTIDOCUMENT_RENDER_EXPORT SourceInput
{
    QString path;
    ObjectType type = ObjectType::Text;
    QString text;
};

struct MULTIDOCUMENT_RENDER_EXPORT MarkupNode
{
    enum class Kind { Text, Html, Literal, Markdown, Lines, Include, Included, Extension };

    Kind kind = Kind::Text;
    SourceSpan source;
    QString text;
    QString tagName;
    QMap<QString, QString> attributes;
    bool closing = false;
    bool selfClosing = false;
    QVector<MarkupNode> children;
    ObjectType inputType = ObjectType::Text;
    std::shared_ptr<const SourceExtensionContent> extension;
};

struct MULTIDOCUMENT_RENDER_EXPORT ParsedSource
{
    SourceInput input;
    QVector<MarkupNode> nodes;
};

} // namespace multidocument::render
