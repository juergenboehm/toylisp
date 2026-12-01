#pragma once

#include "multidocument.h"
#include "renderdata.h"
#include <memory>
#include <QTextDocument>

namespace multidocument::render {

// Borrowed for this synchronous call only; empty objectId selects the main object.
struct MULTIDOCUMENT_RENDER_EXPORT RenderRequest
{
    const MultiDocument &snapshot;
    QString objectId;
};

// Owns a detached document and all resource state it may need after the renderer
// and snapshot are destroyed. A viewer borrows document(); it never adopts it.
class MULTIDOCUMENT_RENDER_EXPORT RenderResult
{
public:
    virtual ~RenderResult();

    virtual QTextDocument *document() const = 0;

    virtual const QString &html() const = 0;

    virtual const QVector<SourceMapping> &sourceMappings() const = 0;

    virtual const QVector<PackageReference> &references() const = 0;

    virtual bool isPackageValidated() const = 0;
};

// QtGui-only extension point. No sessions, widgets, filesystem I/O, event loops,
// jobs or evaluators. Implementations read only the supplied value snapshot.
class MULTIDOCUMENT_RENDER_EXPORT Renderer
{
public:
    virtual ~Renderer();

    // Clears stale diagnostics and publishes only a complete validated result.
    // Failure, including a malformed implementation result, preserves output.
    bool render(
        const RenderRequest &request,
        std::unique_ptr<RenderResult> &output,
        Diagnostic &error) const;

protected:
    virtual std::unique_ptr<RenderResult> build(
        const RenderRequest &request, Diagnostic &error) const = 0;
};

} // namespace multidocument::render
