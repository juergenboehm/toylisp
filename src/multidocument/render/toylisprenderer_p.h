#pragma once

#include "composer.h"
#include "toylisprenderer.h"

namespace multidocument::render {

class ToyLispRenderResult final : public RenderResult
{
public:
    explicit ToyLispRenderResult(std::unique_ptr<RenderCandidate> candidate);

    QTextDocument *document() const override;

    const QString &html() const override;

    const QVector<SourceMapping> &sourceMappings() const override;

    const QVector<PackageReference> &references() const override;

    bool isPackageValidated() const override;

private:
    std::unique_ptr<RenderCandidate> candidate;
};

} // namespace multidocument::render
