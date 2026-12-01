#pragma once

#include <multidocument/renderer.h>
#include <QObject>
#include <QStringList>

enum class RenderFixtureMode {
    Valid,
    Error,
    Empty,
    MissingDocument,
    Unvalidated,
    Parented,
    ErrorResult
};

class FixtureRenderResult final : public multidocument::render::RenderResult
{
public:
    FixtureRenderResult();

    QTextDocument *document() const override;

    const QString &html() const override;

    const QVector<multidocument::render::SourceMapping> &sourceMappings() const override;

    const QVector<multidocument::render::PackageReference> &references() const override;

    bool isPackageValidated() const override;

    QObject documentParent;
    std::unique_ptr<QTextDocument> text;
    QString generatedHtml;
    QVector<multidocument::render::SourceMapping> mappings;
    QVector<multidocument::render::PackageReference> links;
    bool validated = true;
};

// Small, deliberately different renderer; no ToyLisp parser or application API.
class FixtureRenderer final : public multidocument::render::Renderer
{
public:
    RenderFixtureMode mode = RenderFixtureMode::Valid;
    mutable QStringList requestedObjects;
    mutable QStringList inputs;

protected:
    std::unique_ptr<multidocument::render::RenderResult> build(
        const multidocument::render::RenderRequest &request,
        multidocument::render::Diagnostic &error) const override;
};
