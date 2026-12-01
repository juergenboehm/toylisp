#pragma once

#include <multidocument/renderprofile.h>
#include <multidocument/sourceparser.h>

enum class SourceFixtureMode {
    Valid,
    NoMatch,
    MatchError,
    InvalidStatus,
    EmptyRange,
    LongRange,
    MissingContent,
    MissingReader,
    PrepareError,
    RenderError
};

struct SourceFixtureProbe
{
    QStringList preparedPaths;
    QVector<multidocument::render::SourceExtensionContext> contexts;
};

class FixtureSourceContent final : public multidocument::render::SourceExtensionContent
{
public:
    FixtureSourceContent(QString html, bool fails);

    bool render(QString &html, multidocument::render::Diagnostic &error) const override;

private:
    QString html;
    bool fails;
};

class FixtureSourceReader final : public multidocument::render::SourceExtensionReader
{
public:
    FixtureSourceReader(
        multidocument::render::SourceInput source,
        SourceFixtureMode mode,
        QString html,
        std::shared_ptr<SourceFixtureProbe> probe);

    multidocument::render::SourceMatchStatus match(
        const multidocument::render::SourceExtensionContext &context,
        multidocument::render::SourceExtensionMatch &output,
        multidocument::render::Diagnostic &error) const override;

private:
    multidocument::render::SourceInput source;
    SourceFixtureMode mode;
    QString html;
    std::shared_ptr<SourceFixtureProbe> probe;
};

// Deliberately independent of ToyLisp's markers and types; also built after installation.
class FixtureSourceExtension final : public multidocument::render::SourceExtension
{
public:
    SourceFixtureMode mode = SourceFixtureMode::Valid;
    QString html = "<p class='custom'>Custom fragment</p>";
    QString css = ".custom { color: #112233; }";
    std::shared_ptr<SourceFixtureProbe> probe = std::make_shared<SourceFixtureProbe>();

    std::unique_ptr<multidocument::render::SourceExtensionReader> prepare(
        const multidocument::render::SourceInput &source,
        multidocument::render::Diagnostic &error) const override;

    QString styleSheet() const override;
};

class FixtureParagraphClassifier final : public multidocument::render::ParagraphClassifier
{
public:
    QStringList classes(const QString &visibleText) const override;
};
