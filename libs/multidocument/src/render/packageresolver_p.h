#pragma once

#include "multidocument/multidocument.h"
#include "multidocument/sourceparser.h"
#include "packageresources_p.h"
#include "references_p.h"
#include <memory>
#include <optional>
#include <QSet>

namespace multidocument::render {

class PackageResolver
{
public:
    explicit PackageResolver(const MultiDocument &snapshot, SourceExtensions extensions = {});

    bool prepare(
        const QString &objectId,
        ParsedSource &source,
        std::optional<SourceInput> &styleSheet,
        Diagnostic &error);

    bool rewriteFragment(QString &html, const SourceSpan &source, Diagnostic &error);

    bool rewriteStyleDefaults(QString &css, const SourceSpan &source, Diagnostic &error);

    std::shared_ptr<PackageResources> resources() const;

    const QVector<PackageReference> &references() const;

private:
    bool read(const DocumentObject &object, SourceInput &input, Diagnostic &error);

    bool expand(QVector<MarkupNode> &nodes, int depth, Diagnostic &error);

    bool include(MarkupNode &node, int depth, Diagnostic &error);

    bool rewriteTag(MarkupNode &node, Diagnostic &error);

    bool rewriteCss(QString &css, const SourceSpan &source, Diagnostic &error);

    bool reference(
        ReferenceKind kind,
        const QString &value,
        const SourceSpan &source,
        QString &rewritten,
        Diagnostic &error);

    bool resolve(
        ReferenceKind kind,
        const QString &value,
        const SourceSpan &source,
        const DocumentObject *&object,
        QUrl &url,
        Diagnostic &error);

    bool image(const DocumentObject &object, const SourceSpan &source, Diagnostic &error);

    bool style(const DocumentObject &object, const SourceSpan &source, Diagnostic &error);

    SourceSpan origin(const SourceSpan &source, const QString &value) const;

    static bool flatten(const QVector<MarkupNode> &nodes, QString &html);

    const MultiDocument &snapshot;
    SourceExtensions extensions;
    std::shared_ptr<PackageResources> catalog;
    QHash<QString, ParsedSource> parsed;
    QHash<QString, SourceInput> inputs;
    QHash<QString, SourceInput> styles;
    QVector<PackageReference> recorded;
    QStringList activeIncludes;
    QSet<QString> activeStyles;
    QSet<QString> images;
    std::optional<SourceSpan> fragmentOrigin;
    qint64 expandedCharacters = 0;
    qint64 imagePixels = 0;
    int expandedNodes = 0;
};

} // namespace multidocument::render
