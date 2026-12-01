#pragma once

#include "multidocument/documentobject.h"
#include "multidocument/renderdata.h"
#include <memory>
#include <QMap>
#include <QVector>

namespace multidocument::render {

struct SourceInput
{
    QString path;
    ObjectType type = ObjectType::Text;
    QString text;
};

struct StoredEvaluation
{
    QString input;
    QString output;
    QString evaluator;
    SourceSpan inputSource;
    SourceSpan outputSource;
};

struct MarkupNode
{
    enum class Kind { Text, Html, Literal, Markdown, Lines, Include, Included, Evaluation, Verse };

    Kind kind = Kind::Text;
    SourceSpan source;
    QString text;
    QString tagName;
    QMap<QString, QString> attributes;
    bool closing = false;
    bool selfClosing = false;
    QVector<MarkupNode> children;
    ObjectType inputType = ObjectType::Text;
    std::shared_ptr<const StoredEvaluation> evaluation;
};

struct ParsedSource
{
    SourceInput input;
    QVector<MarkupNode> nodes;
};

} // namespace multidocument::render
