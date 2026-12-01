#pragma once

#include "renderdata.h"
#include <memory>

namespace multidocument::render {

struct SourceInput;

// An owned, opaque source fragment. Rendering returns HTML, never source syntax.
class MULTIDOCUMENT_RENDER_EXPORT SourceExtensionContent
{
public:
    virtual ~SourceExtensionContent();

    virtual bool render(QString &html, Diagnostic &error) const = 0;
};

struct MULTIDOCUMENT_RENDER_EXPORT SourceExtensionContext
{
    int offset = 0;
    QString enclosingTag;
};

struct MULTIDOCUMENT_RENDER_EXPORT SourceExtensionMatch
{
    int end = 0;
    std::shared_ptr<const SourceExtensionContent> content;
};

enum class SourceMatchStatus { NoMatch, Matched, Error };

// Prepared once for a source. The scanner calls match only in active text
// contexts, never inside HTML attributes/comments/raw text, pre/code or Markdown code.
class MULTIDOCUMENT_RENDER_EXPORT SourceExtensionReader
{
public:
    virtual ~SourceExtensionReader();

    virtual SourceMatchStatus match(
        const SourceExtensionContext &context,
        SourceExtensionMatch &output,
        Diagnostic &error) const = 0;
};

class MULTIDOCUMENT_RENDER_EXPORT SourceExtension
{
public:
    virtual ~SourceExtension();

    virtual std::unique_ptr<SourceExtensionReader> prepare(
        const SourceInput &source, Diagnostic &error) const = 0;

    // Low-priority defaults, in configured extension order.
    virtual QString styleSheet() const;
};

using SourceExtensions = QVector<std::shared_ptr<const SourceExtension>>;

} // namespace multidocument::render
