#include "testrenderer.h"

using namespace multidocument;
using namespace multidocument::render;

FixtureRenderResult::FixtureRenderResult()
    : text(std::make_unique<QTextDocument>())
{
    text->setUndoRedoEnabled(false);
}

QTextDocument *FixtureRenderResult::document() const
{
    return text.get();
}

const QString &FixtureRenderResult::html() const
{
    return generatedHtml;
}

const QVector<SourceMapping> &FixtureRenderResult::sourceMappings() const
{
    return mappings;
}

const QVector<PackageReference> &FixtureRenderResult::references() const
{
    return links;
}

bool FixtureRenderResult::isPackageValidated() const
{
    return validated;
}

std::unique_ptr<RenderResult> FixtureRenderer::build(
    const RenderRequest &request, Diagnostic &error) const
{
    const auto id = request.objectId.isEmpty() ? request.snapshot.mainObjectId() : request.objectId;
    const auto *object = request.snapshot.object(id);
    requestedObjects.append(request.objectId);
    if (!object) {
        error = {{}, "Fixture target is missing."};
        return {};
    }
    inputs.append(QString::fromUtf8(object->data));
    if (mode == RenderFixtureMode::Error || mode == RenderFixtureMode::ErrorResult)
        error = {{object->metadata.path, 2, 1, 3, 4}, "Fixture renderer failed."};
    if (mode == RenderFixtureMode::Error || mode == RenderFixtureMode::Empty)
        return {};
    auto result = std::make_unique<FixtureRenderResult>();
    result->generatedHtml = "<p>Alternative: " + inputs.last().toHtmlEscaped() + "</p>";
    result->text->setHtml(result->generatedHtml);
    result->text->setBaseUrl(
        QUrl("multidocument://" + request.snapshot.id() + "/" + object->metadata.path));
    result->mappings.append({0, result->generatedHtml.size(), {object->metadata.path}});
    result->links.append(
        {ReferenceKind::Link, {object->metadata.path}, {}, {}, QUrl("https://example.invalid/")});
    for (const auto &entry : request.snapshot.objects()) {
        if (entry.metadata.id == id
            || (entry.metadata.type != ObjectType::Text && entry.metadata.type != ObjectType::Html))
            continue;
        auto url = result->text->baseUrl();
        url.setPath("/" + entry.metadata.path);
        result->links.append(
            {ReferenceKind::Link,
             {object->metadata.path},
             entry.metadata.id,
             entry.metadata.path,
             url});
    }
    result->validated = mode != RenderFixtureMode::Unvalidated;
    if (mode == RenderFixtureMode::MissingDocument)
        result->text.reset();
    if (mode == RenderFixtureMode::Parented)
        result->text->setParent(&result->documentParent);
    return result;
}
