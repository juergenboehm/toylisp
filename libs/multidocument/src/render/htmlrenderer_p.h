#pragma once

#include "composer_p.h"
#include "multidocument/htmlrenderer.h"

namespace multidocument::render {

class HtmlRenderResult final : public RenderResult
{
public:
    explicit HtmlRenderResult(std::unique_ptr<RenderCandidate> candidate);

    QTextDocument *document() const override;

    const QString &html() const override;

    const QVector<SourceMapping> &sourceMappings() const override;

    const QVector<PackageReference> &references() const override;

    bool isPackageValidated() const override;

private:
    std::unique_ptr<RenderCandidate> candidate;
};

} // namespace multidocument::render
