#include "sourceextensiontests.h"

using namespace multidocument;
using namespace multidocument::render;

QVector<MarkupNode> SourceExtensionTests::fragments(const QVector<MarkupNode> &nodes)
{
    QVector<MarkupNode> result;
    for (const auto &node : nodes) {
        if (node.kind == MarkupNode::Kind::Extension)
            result.append(node);
        result += fragments(node.children);
    }
    return result;
}

void SourceExtensionTests::neutralDefault()
{
    const SourceInput input{
        "main.txt",
        ObjectType::Text,
        ">>\nexample\n==macro\nPadapāṭha: रामः\nGrammatik: rāmaḥ (_)\n##\n@@demo"};
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY(SourceParser::parse(input, parsed, error));
    QVERIFY(fragments(parsed.nodes).isEmpty());
    QCOMPARE(parsed.nodes.size(), 1);
    QCOMPARE(parsed.nodes.first().text, input.text);
}

void SourceExtensionTests::activeContexts_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("tag");
    QTest::newRow("plain") << "@@demo" << "";
    QTest::newRow("html-paragraph") << "<p>@@demo</p>" << "";
    QTest::newRow("lines") << "<lines>@@demo</lines>" << "lines";
    QTest::newRow("markdown") << "<markdown>\n@@demo\n</markdown>" << "markdown";
    QTest::newRow("markdown-list") << "<markdown>\n- @@demo\n</markdown>" << "markdown";
    QTest::newRow("markdown-quote") << "<markdown>\n> @@demo\n</markdown>" << "markdown";
    QTest::newRow("after-inline-code") << "<markdown>`code` @@demo</markdown>" << "markdown";
}

void SourceExtensionTests::activeContexts()
{
    QFETCH(QString, text);
    QFETCH(QString, tag);
    for (auto type : {ObjectType::Text, ObjectType::Html}) {
        auto extension = std::make_shared<FixtureSourceExtension>();
        ParsedSource parsed;
        Diagnostic error;
        QVERIFY2(
            SourceParser::parse({"parts/input.txt", type, text}, parsed, error, {extension}),
            qPrintable(error.toString()));
        const auto nodes = fragments(parsed.nodes);
        QCOMPARE(nodes.size(), 1);
        QCOMPARE(nodes.first().source.offset, text.indexOf("@@demo"));
        QCOMPARE(nodes.first().source.length, 6);
        QCOMPARE(extension->probe->preparedPaths, QStringList{"parts/input.txt"});
        bool foundContext = false;
        for (const auto &context : extension->probe->contexts) {
            if (context.offset == text.indexOf("@@demo")) {
                QCOMPARE(context.enclosingTag, tag);
                foundContext = true;
            }
        }
        QVERIFY(foundContext);
    }
}

void SourceExtensionTests::protectedContexts_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("pre") << "<pre>@@demo</pre>";
    QTest::newRow("code") << "<code>@@demo</code>";
    QTest::newRow("nested-code") << "<pre><code>@@demo</code></pre>";
    QTest::newRow("comment") << "<!-- @@demo -->";
    QTest::newRow("attribute") << "<span title='@@demo'>ordinary</span>";
    QTest::newRow("style") << "<style>@@demo</style>";
    QTest::newRow("script") << "<script>@@demo</script>";
    QTest::newRow("title") << "<title>@@demo</title>";
    QTest::newRow("textarea") << "<textarea>@@demo</textarea>";
    QTest::newRow("inline") << "<markdown>`@@demo`</markdown>";
    QTest::newRow("fence") << "<markdown>\n```\n@@demo\n```\n</markdown>";
    QTest::newRow("tilde-fence") << "<markdown>\n~~~\n@@demo\n~~~\n</markdown>";
    QTest::newRow("indented") << "<markdown>\n    @@demo\n</markdown>";
    QTest::newRow("tabbed") << "<markdown>\n\t@@demo\n</markdown>";
    QTest::newRow("quote-fence") << "<markdown>\n> ```\n> @@demo\n> ```\n</markdown>";
    QTest::newRow("list-fence") << "<markdown>\n- ```\n  @@demo\n  ```\n</markdown>";
}

void SourceExtensionTests::protectedContexts()
{
    QFETCH(QString, text);
    auto extension = std::make_shared<FixtureSourceExtension>();
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY2(
        SourceParser::parse({"input.txt", ObjectType::Text, text}, parsed, error, {extension}),
        qPrintable(error.toString()));
    QVERIFY(fragments(parsed.nodes).isEmpty());
    for (const auto &context : extension->probe->contexts)
        QVERIFY(context.offset != text.indexOf("@@demo"));
}

void SourceExtensionTests::orderedReadersAndLifetime()
{
    ParsedSource parsed;
    Diagnostic error;
    {
        auto first = std::make_shared<FixtureSourceExtension>();
        auto second = std::make_shared<FixtureSourceExtension>();
        first->html = "<p>First</p>";
        second->html = "<p>Second</p>";
        QVERIFY(
            SourceParser::parse(
                {"input.txt", ObjectType::Text, "@@demo@@demo"}, parsed, error, {first, second}));
        QCOMPARE(fragments(parsed.nodes).size(), 2);
        QCOMPARE(first->probe->preparedPaths.size(), 1);
        QCOMPARE(second->probe->preparedPaths.size(), 1);
        QVERIFY(second->probe->contexts.isEmpty());
        first->mode = SourceFixtureMode::NoMatch;
        QVERIFY(
            SourceParser::parse(
                {"input.txt", ObjectType::Text, "@@demo"}, parsed, error, {first, second}));
    }
    QString html;
    QVERIFY(parsed.nodes.first().extension->render(html, error));
    QCOMPARE(html, QStringLiteral("<p>Second</p>"));
}

void SourceExtensionTests::invalidExtensions_data()
{
    QTest::addColumn<int>("mode");
    QTest::newRow("null-extension") << -1;
    QTest::newRow("missing-reader") << int(SourceFixtureMode::MissingReader);
    QTest::newRow("prepare-error") << int(SourceFixtureMode::PrepareError);
    QTest::newRow("match-error") << int(SourceFixtureMode::MatchError);
    QTest::newRow("invalid-status") << int(SourceFixtureMode::InvalidStatus);
    QTest::newRow("empty-range") << int(SourceFixtureMode::EmptyRange);
    QTest::newRow("long-range") << int(SourceFixtureMode::LongRange);
    QTest::newRow("missing-content") << int(SourceFixtureMode::MissingContent);
}

void SourceExtensionTests::invalidExtensions()
{
    QFETCH(int, mode);
    auto extension = std::make_shared<FixtureSourceExtension>();
    extension->mode = static_cast<SourceFixtureMode>(mode);
    SourceExtensions extensions{mode < 0 ? nullptr : extension};
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY(SourceParser::parse({"original.txt", ObjectType::Text, "Keep me"}, parsed, error));
    QVERIFY(!SourceParser::parse(
        {"broken.txt", ObjectType::Text, "line\r\n😀 @@demo"}, parsed, error, extensions));
    QCOMPARE(parsed.input.path, QStringLiteral("original.txt"));
    QCOMPARE(parsed.nodes.first().text, QStringLiteral("Keep me"));
    QVERIFY(!error.message.isEmpty());
    QCOMPARE(error.source.path, QStringLiteral("broken.txt"));
    if (mode >= 0 && mode != int(SourceFixtureMode::MissingReader)
        && mode != int(SourceFixtureMode::PrepareError)) {
        QCOMPARE(error.source.line, 2);
        QCOMPARE(error.source.column, 4);
        QCOMPARE(error.source.offset, 9);
    }
}

void SourceExtensionTests::generatedHtmlIsOpaque()
{
    ParsedSource parsed;
    Diagnostic error;
    const SourceInput input{
        "generated.html",
        ObjectType::Html,
        "<include href=missing><markdown>@@demo</markdown><lines/>"};
    QVERIFY(SourceParser::parseHtmlFragment(input, parsed, error));
    QVERIFY(fragments(parsed.nodes).isEmpty());
    QString reconstructed;
    for (const auto &node : parsed.nodes) {
        QVERIFY(node.kind == MarkupNode::Kind::Html || node.kind == MarkupNode::Kind::Text);
        reconstructed += node.text;
    }
    QCOMPARE(reconstructed, input.text);
    QVERIFY(!SourceParser::parse(input, parsed, error));
    QCOMPARE(parsed.input.text, input.text);
    QVERIFY(!SourceParser::parseHtmlFragment({"bad.txt", ObjectType::Text, "hello"}, parsed, error));
    QCOMPARE(parsed.input.path, input.path);
}

void SourceExtensionTests::sourceLocations()
{
    const QString text = "😀 x\r\ny\rz\n";
    const SourceLocations locations(text, {"source.txt", 10, text.size(), 7, 5});
    auto span = locations.at(3, 1);
    QCOMPARE(span.path, QStringLiteral("source.txt"));
    QCOMPARE(span.offset, 13);
    QCOMPARE(span.line, 7);
    QCOMPARE(span.column, 8);
    span = locations.at(6, 1);
    QCOMPARE(span.line, 8);
    QCOMPARE(span.column, 1);
    span = locations.at(8, 1);
    QCOMPARE(span.line, 9);
    QCOMPARE(span.column, 1);
    QCOMPARE(locations.at(-3, -1).offset, 10);
    QCOMPARE(locations.at(999, 999).length, 0);
}

QTEST_MAIN(SourceExtensionTests)
