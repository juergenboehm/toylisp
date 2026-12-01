#pragma once

#include "composer_p.h"
#include <functional>

namespace multidocument::render {

using FragmentTransform = std::function<bool(QString &, const SourceSpan &, Diagnostic &)>;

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
        Diagnostic &error,
        const std::shared_ptr<PackageResources> &package = {},
        const FragmentTransform &transform = {},
        const std::shared_ptr<const ParagraphClassifier> &classifier = {});

    const QVector<ResourceRequest> &unresolvedResources() const;

private:
    bool nodes(const QVector<MarkupNode> &input, bool paragraphs, bool lines, MappedHtml &output);

    bool custom(const MarkupNode &node, MappedHtml &output);

    bool collectStyles(QVector<MarkupNode> &nodes);

    bool append(MappedHtml &output, const QString &text, const SourceSpan &source);

    bool append(MappedHtml &output, const MappedHtml &fragment);

    static QString escapedText(const QString &text);

    QString paragraphClasses(const QString &html) const;

    static QString attributes(const MarkupNode &node, const QString &defaultClass);

    static bool blockTag(const QString &name);

    Diagnostic diagnostic;
    MappedHtml styles;
    QString effectiveCss;
    QUrl baseUrl;
    QVector<ResourceRequest> requests;
    std::shared_ptr<PackageResources> package;
    FragmentTransform transform;
    std::shared_ptr<const ParagraphClassifier> classifier;
};

} // namespace multidocument::render
