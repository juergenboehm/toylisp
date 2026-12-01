#include "testsourceextension.h"

using namespace multidocument::render;

FixtureSourceContent::FixtureSourceContent(QString html, bool fails)
    : html(std::move(html))
    , fails(fails)
{}

bool FixtureSourceContent::render(QString &output, Diagnostic &error) const
{
    if (fails) {
        error.message = "Custom render failure.";
        return false;
    }
    output = html;
    return true;
}

FixtureSourceReader::FixtureSourceReader(
    SourceInput source,
    SourceFixtureMode mode,
    QString html,
    std::shared_ptr<SourceFixtureProbe> probe)
    : source(std::move(source))
    , mode(mode)
    , html(std::move(html))
    , probe(std::move(probe))
{}

SourceMatchStatus FixtureSourceReader::match(
    const SourceExtensionContext &context, SourceExtensionMatch &output, Diagnostic &error) const
{
    probe->contexts.append(context);
    if (mode == SourceFixtureMode::NoMatch || source.text.midRef(context.offset, 6) != "@@demo")
        return SourceMatchStatus::NoMatch;
    if (mode == SourceFixtureMode::MatchError) {
        error.message = "Custom match failure.";
        return SourceMatchStatus::Error;
    }
    if (mode == SourceFixtureMode::InvalidStatus)
        return static_cast<SourceMatchStatus>(123);
    output.end = context.offset + 6;
    if (mode == SourceFixtureMode::EmptyRange)
        output.end = context.offset;
    if (mode == SourceFixtureMode::LongRange)
        output.end = source.text.size() + 1;
    if (mode != SourceFixtureMode::MissingContent)
        output.content
            = std::make_shared<FixtureSourceContent>(html, mode == SourceFixtureMode::RenderError);
    return SourceMatchStatus::Matched;
}

std::unique_ptr<SourceExtensionReader> FixtureSourceExtension::prepare(
    const SourceInput &source, Diagnostic &error) const
{
    probe->preparedPaths.append(source.path);
    if (mode == SourceFixtureMode::PrepareError)
        error.message = "Custom preparation failure.";
    if (mode == SourceFixtureMode::MissingReader)
        return {};
    return std::make_unique<FixtureSourceReader>(source, mode, html, probe);
}

QString FixtureSourceExtension::styleSheet() const
{
    return css;
}

QStringList FixtureParagraphClassifier::classes(const QString &visibleText) const
{
    return visibleText == "consumer" ? QStringList{"fixture"} : QStringList{};
}
