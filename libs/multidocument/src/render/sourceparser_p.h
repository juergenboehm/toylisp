#pragma once

#include "multidocument/sourceparser.h"
#include <vector>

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
    SourceScanner(
        const SourceInput &input, const SourceExtensions &extensions, bool sourceSyntax = true);

    bool parse(ParsedSource &output, Diagnostic &error);

private:
    SourceSpan span(int start, int end) const;

    bool fail(int position, const QString &message);

    bool scan(QVector<MarkupNode> &nodes, const QString &endTag, int opening, int depth);

    bool readTag(int start, HtmlToken &token, bool literal) const;

    bool readAttributes(const HtmlToken &token, QMap<QString, QString> &attributes);

    void appendText(QVector<MarkupNode> &nodes, int start, int end);

    bool scanExtension(
        QVector<MarkupNode> &nodes, int &textStart, const QString &endTag, bool &matched);

    int markdownCodeEnd(int start) const;

    int markdownMarker(int start, bool list) const;

    int lineEnd(int start) const;

    static bool isOwnTag(const QString &name);

    const SourceInput &input;
    SourceExtensions extensions;
    SourceLocations locations;
    bool sourceSyntax;
    int position = 0;
    int nodeCount = 0;
    Diagnostic diagnostic;
    std::vector<std::unique_ptr<SourceExtensionReader>> readers;
};

} // namespace multidocument::render
