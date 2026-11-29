#pragma once

#include "multidocument/documentobject.h"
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

// Offsets/lengths use QString's UTF-16 units; line/column are one-based.
struct SourceSpan
{
    QString path;
    int offset = 0;
    int length = 0;
    int line = 1;
    int column = 1;
};

struct Diagnostic
{
    SourceSpan source;
    QString message;

    QString toString() const;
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

struct SourceMapping
{
    int htmlOffset = 0;
    int htmlLength = 0;
    SourceSpan source;
};

} // namespace multidocument::render
