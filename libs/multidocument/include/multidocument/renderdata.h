#pragma once

#include "multidocument/render_export.h"
#include <QString>
#include <QUrl>
#include <QVector>

namespace multidocument::render {

// UTF-16 offsets/lengths; one-based line and column, including original path.
struct MULTIDOCUMENT_RENDER_EXPORT SourceSpan
{
    QString path;
    int offset = 0;
    int length = 0;
    int line = 1;
    int column = 1;
};

struct MULTIDOCUMENT_RENDER_EXPORT Diagnostic
{
    SourceSpan source;
    QString message;

    QString toString() const;
};

class MULTIDOCUMENT_RENDER_EXPORT SourceLocations
{
public:
    SourceLocations(const QString &text, const SourceSpan &source);

    // Clamps relative offsets and lengths to the supplied text.
    SourceSpan at(int offset, int length = 0) const;

private:
    SourceSpan source;
    QVector<int> lines;
    int textLength = 0;
};

struct MULTIDOCUMENT_RENDER_EXPORT SourceMapping
{
    int htmlOffset = 0;
    int htmlLength = 0;
    SourceSpan source;
};

enum class ReferenceKind { Include, Image, StyleSheet, CssAsset, Link };

struct MULTIDOCUMENT_RENDER_EXPORT PackageReference
{
    ReferenceKind kind = ReferenceKind::Link;
    SourceSpan source;
    QString objectId;
    QString path;
    QUrl url;
};

} // namespace multidocument::render
