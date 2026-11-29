#pragma once

#include "evaluationblocks_p.h"
#include "sourceparser.h"

namespace multidocument::render {

struct HtmlToken
{
    int start = 0;
    int end = 0;
    int attributesStart = 0;
    int attributesEnd = 0;
    QString name;
    bool closing = false;
    bool selfClosing = false;
    bool complete = false;
};

class SourceScanner
{
public:
    explicit SourceScanner(const SourceInput &input);

    bool parse(ParsedSource &output, Diagnostic &error);

private:
    SourceSpan span(int start, int end) const;

    bool fail(int position, const QString &message);

    bool scan(QVector<MarkupNode> &nodes, const QString &endTag, int opening, int depth);

    bool readTag(int start, HtmlToken &token, bool literal) const;

    bool readAttributes(const HtmlToken &token, QMap<QString, QString> &attributes);

    void appendText(QVector<MarkupNode> &nodes, int start, int end);

    int markdownCodeEnd(int start) const;

    int markdownMarker(int start, bool list) const;

    int lineEnd(int start) const;

    static bool isOwnTag(const QString &name);

    const SourceInput &input;
    QVector<int> lineStarts;
    int position = 0;
    int nodeCount = 0;
    Diagnostic diagnostic;
    StoredEvaluationIndex evaluations;
};

} // namespace multidocument::render
