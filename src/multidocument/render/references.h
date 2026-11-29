#pragma once

#include "source.h"
#include <QUrl>

namespace multidocument::render {

enum class ReferenceKind { Include, Image, StyleSheet, CssAsset, Link };

struct PackageReference
{
    ReferenceKind kind = ReferenceKind::Link;
    SourceSpan source;
    QString objectId;
    QString path;
    QUrl url;
};

} // namespace multidocument::render
