#pragma once

#include "composer.h"

namespace multidocument::render {

struct MappedHtml
{
    QString text;
    QVector<SourceMapping> mappings;
};

class HtmlComposer
{
public:
    bool render(
        const ParsedSource &source,
        const std::optional<SourceInput> &styleSheet,
        const QString &baseStyleSheet,
        MappedHtml &output,
        Diagnostic &error);

    const QVector<ResourceRequest> &unresolvedResources() const;

private:
    bool nodes(const QVector<MarkupNode> &input, bool paragraphs, bool lines, MappedHtml &output);

    bool custom(const MarkupNode &node, MappedHtml &output);

    bool collectStyles(QVector<MarkupNode> &nodes);

    bool append(MappedHtml &output, const QString &text, const SourceSpan &source);

    bool append(MappedHtml &output, const MappedHtml &fragment);

    static QString escapedText(const QString &text);

    static bool devanagari(const QString &html);

    static QString attributes(const MarkupNode &node, const QString &defaultClass);

    static bool blockTag(const QString &name);

    Diagnostic diagnostic;
    MappedHtml styles;
    QString effectiveCss;
    QUrl baseUrl;
    QVector<ResourceRequest> requests;
};

} // namespace multidocument::render
