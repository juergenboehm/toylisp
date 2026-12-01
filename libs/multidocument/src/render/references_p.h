#pragma once

#include "multidocument/renderdata.h"
#include <functional>

namespace multidocument::render {

using ReferenceTransform = std::function<
    bool(ReferenceKind, const QString &, const SourceSpan &, QString &, Diagnostic &)>;

struct HtmlAttribute
{
    QString name;
    QString value;
    int start = 0;
    int end = 0;
    int valueStart = 0;
};

class MULTIDOCUMENT_RENDER_EXPORT ReferenceText
{
public:
    static QVector<HtmlAttribute> htmlAttributes(const QString &tag);

    static QString decodeHtml(const QString &text);

    static QString decodeCss(const QString &text);

    static bool rewriteCss(
        const QString &text,
        const SourceSpan &source,
        const ReferenceTransform &transform,
        QString &output,
        Diagnostic &error);

private:
    static int cssEscapeEnd(const QString &text, int start);

    static int cssStringEnd(const QString &text, int start);
};

} // namespace multidocument::render
