#include "multidocumentrendertests.h"

#include "multidocument/multidocumentsession.h"
#include <QAbstractTextDocumentLayout>
#include <QDataStream>
#include <QImage>
#include <QPainter>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextLayout>
#include <QTextList>
#include <QTextTable>

using namespace multidocument;
using namespace multidocument::render;

std::unique_ptr<RenderCandidate> MultiDocumentRenderTests::compose(
    const QString &text, ObjectType type, const QString &css)
{
    Diagnostic error;
    std::unique_ptr<RenderCandidate> candidate;
    std::optional<SourceInput> style;
    if (!css.isNull())
        style = SourceInput{"style.css", ObjectType::Css, css};
    if (!Composer::compose({"chapter/main.txt", type, text}, style, candidate, error))
        qFatal("%s", qPrintable(error.toString()));
    return candidate;
}

int MultiDocumentRenderTests::countLines(QTextDocument &document)
{
    document.documentLayout()->documentSize();
    int count = 0;
    for (auto block = document.begin(); block.isValid(); block = block.next())
        count += block.layout()->lineCount();
    return count;
}

int MultiDocumentRenderTests::countIncludes(const QVector<MarkupNode> &nodes)
{
    int count = 0;
    for (const auto &node : nodes)
        count += (node.kind == MarkupNode::Kind::Include) + countIncludes(node.children);
    return count;
}

QByteArray MultiDocumentRenderTests::snapshot(const MultiDocumentSession &session)
{
    MultiDocument model;
    QString error;
    QByteArray json;
    if (!session.snapshot(model, error) || !model.manifest().toJson(json, error))
        qFatal("Invalid snapshot");
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : model.objects())
        stream << object.data;
    return data;
}

void MultiDocumentRenderTests::paragraphs_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("plain");
    QTest::addColumn<int>("paragraphs");
    QTest::newRow("lf") << "first\nsecond\n\nthird" << "first second\nthird" << 2;
    QTest::newRow("crlf") << "first\r\nsecond\r\n \t\r\nthird" << "first second\nthird" << 2;
    QTest::newRow("cr") << "first\rsecond\r\rthird" << "first second\nthird" << 2;
    QTest::newRow("blank") << "\n\n  \n" << "" << 0;
    QTest::newRow("standalone-comment") << "<!-- a comment -->\n\nvisible" << "visible" << 1;
    QTest::newRow("inline") << "a <b>b</b> and <span class=\"x\">c</span>" << "a b and c" << 1;
    QTest::newRow("blocks") << "before\n<h1>Heading</h1><p>explicit</p>\nafter"
                            << "before\nHeading\nexplicit\nafter" << 3;
    QTest::newRow("div") << "<div>first\n\nsecond</div>" << "first second" << 0;
    QTest::newRow("doctype") << "<!DOCTYPE html><h1>Title</h1><p>paragraph</p>"
                             << "Title\nparagraph" << 1;
    QTest::newRow("comparison") << "a < b && c > d" << "a < b && c > d" << 1;
    QTest::newRow("entities") << "&lt;lines&gt; &amp; &#x0930; &gt;" << "<lines> & र >" << 1;
    QTest::newRow("unmarked-markdown") << "## Title\n**bold** and $\\frac{x}{y}$"
                                       << "## Title **bold** and $\\frac{x}{y}$" << 1;
}

void MultiDocumentRenderTests::paragraphs()
{
    QFETCH(QString, text);
    QFETCH(QString, plain);
    QFETCH(int, paragraphs);
    auto candidate = compose(text);
    QCOMPARE(candidate->document->toPlainText(), plain);
    QCOMPARE(candidate->html.count("<p>"), paragraphs);
    auto html = compose("<p>first\n\nsecond</p><span>tail</span>", ObjectType::Html);
    QCOMPARE(html->html, QStringLiteral("<p>first\n\nsecond</p><span>tail</span>"));
}

void MultiDocumentRenderTests::devanagari_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("classified");
    QTest::newRow("virama") << "कुटुम्बकम्" << true;
    QTest::newRow("vowels-and-neutral") << "दूरतस्। भूः १२, 42!" << true;
    QTest::newRow("markup") << "<span class=\"english-name\">रामः</span> — 7" << true;
    QTest::newRow("entity") << "&#x0930;&#x093e;&#x092e;&#x0903;" << true;
    QTest::newRow("mixed") << "रामः rāmaḥ" << false;
    QTest::newRow("greek-entity") << "रामः &alpha;" << false;
    QTest::newRow("punctuation") << "। ॥ १२ 42 !?" << false;
    QTest::newRow("supplementary-letter") << QString::fromUtf8("रामः 𐐀") << false;
}

void MultiDocumentRenderTests::devanagari()
{
    QFETCH(QString, text);
    QFETCH(bool, classified);
    auto candidate = compose(text);
    QCOMPARE(candidate->html.contains("<p class=\"devanagari\">"), classified);
    if (text == "कुटुम्बकम्")
        QCOMPARE(candidate->document->toPlainText(), text);
}

void MultiDocumentRenderTests::linesAndWrap()
{
    const auto longLine = QString("word ").repeated(40);
    auto candidate = compose(
        "<lines class=\"verse\">\r\nfirst\r\n\r\n" + longLine + "\r\nlast\r\n</lines>",
        ObjectType::Text,
        ".verse { color: #123456; font-family: serif; }");
    auto &document = *candidate->document;
    QCOMPARE(document.toPlainText(), "first\n\n" + longLine + "\nlast");
    QCOMPARE(candidate->html.count("<br/>"), 3);
    QCOMPARE(document.find("first").charFormat().foreground().color(), QColor("#123456"));
    QVERIFY(!document.find("first").charFormat().fontFixedPitch());
    document.setTextWidth(900);
    const auto wide = countLines(document);
    document.setTextWidth(150);
    QVERIFY(countLines(document) > wide);
    QCOMPARE(document.blockCount(), 1);
    QVERIFY(document.begin().layout()->lineCount() > 4);
    auto normal = compose("first\nsecond " + longLine);
    normal->document->setTextWidth(150);
    QVERIFY(countLines(*normal->document) > 1);
    QVERIFY(!normal->document->toPlainText().contains('\n'));
    auto unbroken = compose("<lines>" + QString(300, 'x') + "</lines>");
    unbroken->document->setTextWidth(120);
    QVERIFY(countLines(*unbroken->document) > 1);
    QCOMPARE(unbroken->document->toPlainText(), QString(300, 'x'));
}

void MultiDocumentRenderTests::markdownFeatures()
{
    const auto tick = QString(QChar(0x60));
    auto candidate = compose(
        "Unmarked **literal**.\n\n<markdown>\n"
        "# Heading\n\n**bold** and *italic* [link](target.html#anchor)\n\n"
        "- first\n- second\n\n| A | B |\n|---|---|\n| one | two |\n\n"
        "Inline "
        + tick + "<include href=\"fake\">" + tick + "\n\n" + tick.repeated(3)
        + "txt\n<lines>literal</lines>\n</markdown>\n" + tick.repeated(3)
        + "\n</markdown>\n\nAfter");
    auto &document = *candidate->document;
    QVERIFY(document.toPlainText().contains("Unmarked **literal**."));
    QCOMPARE(document.find("Heading").block().blockFormat().headingLevel(), 1);
    QVERIFY(document.find("bold").charFormat().fontWeight() >= QFont::Bold);
    QVERIFY(document.find("italic").charFormat().fontItalic());
    QCOMPARE(document.find("link").charFormat().anchorHref(), QStringLiteral("target.html#anchor"));
    QVERIFY(document.find("first").block().textList());
    QVERIFY(document.find("one").currentTable());
    QVERIFY(document.toPlainText().contains("<include href=\"fake\">"));
    QVERIFY(document.toPlainText().contains("<lines>literal</lines>"));
    QVERIFY(document.toPlainText().contains("</markdown>"));
    QVERIFY(document.toPlainText().endsWith("After"));
}

void MultiDocumentRenderTests::literalContexts_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("visible");
    const auto tick = QString(QChar(0x60));
    QTest::newRow("pre") << "<pre><include href=\"fake\"><lines>one</lines></pre>"
                         << "<include href=\"fake\"><lines>one</lines>";
    QTest::newRow("code") << "A <code><markdown>x</markdown><include></code> B"
                          << "A <markdown>x</markdown><include> B";
    QTest::newRow("escaped") << "&lt;include href=&quot;fake&quot;&gt;"
                             << "<include href=\"fake\">";
    QTest::newRow("inline-code") << "<markdown>" + tick + "<include>" + tick + "</markdown>"
                                 << "<include>";
    QTest::newRow("multi-backtick") << "<markdown>" + tick.repeated(2) + "<include>" + tick + "x"
                                           + tick.repeated(2) + "</markdown>"
                                    << "<include>" + tick + "x";
    QTest::newRow("fence") << "<markdown>\n~~~~\n<include>\n</markdown>\n~~~~\n</markdown>"
                           << "<include>\n</markdown>";
    QTest::newRow("quoted-fence") << "<markdown>\n> ~~~\n> <include>\n> ~~~~\n</markdown>"
                                  << "<include>";
    QTest::newRow("list-fence") << "<markdown>\n- ~~~\n  <include>\n  ~~~~\n</markdown>"
                                << "<include>";
    QTest::newRow("quoted-indent") << "<markdown>\n>     <include>\n</markdown>" << "<include>";
    QTest::newRow("indented-code") << "<markdown>\n    <include>\n    </markdown>\n\n</markdown>"
                                   << "<include>\n</markdown>";
    QTest::newRow("html-code-in-markdown")
        << "<markdown>\n<pre><include><lines></pre>\n</markdown>" << "<include><lines>";
    QTest::newRow("comment") << "shown<!-- <include><markdown> -->" << "shown";
    QTest::newRow("css") << "<style>p::before { content: '<include>'; }</style><p>shown</p>"
                         << "shown";
    QTest::newRow("attribute") << "<p title='<include href=\"fake\">'>shown</p>" << "shown";
    QTest::newRow("broken-tag-in-code")
        << "<markdown><pre><include href=\"unfinished</pre>\n</markdown>"
        << "<include href=\"unfinished";
}

void MultiDocumentRenderTests::literalContexts()
{
    QFETCH(QString, text);
    QFETCH(QString, visible);
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY2(
        SourceParser::parse({"samples.txt", ObjectType::Text, text}, parsed, error),
        qPrintable(error.toString()));
    QCOMPARE(countIncludes(parsed.nodes), 0);
    auto candidate = compose(text);
    QCOMPARE(candidate->document->toPlainText().trimmed(), visible);
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
}

void MultiDocumentRenderTests::syntaxErrors_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("line");
    QTest::newRow("missing-lines") << "start\n\n<lines>\nverse" << 3;
    QTest::newRow("missing-markdown") << "<markdown>\n# title" << 1;
    QTest::newRow("missing-href") << "first\n<include>" << 2;
    QTest::newRow("empty-href") << "<include href=\" \">" << 1;
    QTest::newRow("duplicate-href") << "<include href=\"a\" href=\"b\">" << 1;
    QTest::newRow("unquoted-href") << "<include href=a>" << 1;
    QTest::newRow("unfinished-quote") << "\r\n<include href=\"a>" << 2;
    QTest::newRow("unmatched-end") << "<lines>x</markdown>" << 1;
    QTest::newRow("unexpected-end") << "\n</lines>" << 2;
    QTest::newRow("paired-include") << "<include href=\"x\"></include>" << 1;
    QTest::newRow("self-closing-lines") << "<lines/>" << 1;
    QTest::newRow("closing-attributes") << "<lines>x</lines class=\"x\">" << 1;
}

void MultiDocumentRenderTests::syntaxErrors()
{
    QFETCH(QString, text);
    QFETCH(int, line);
    ParsedSource parsed;
    parsed.input.path = "unchanged";
    Diagnostic error;
    QVERIFY(!SourceParser::parse({"chapters/test.txt", ObjectType::Text, text}, parsed, error));
    QCOMPARE(error.source.path, QStringLiteral("chapters/test.txt"));
    QCOMPARE(error.source.line, line);
    QVERIFY(error.source.column >= 1);
    QVERIFY(!error.message.isEmpty());
    QVERIFY(error.toString().startsWith("chapters/test.txt:" + QString::number(line) + ":"));
    QCOMPARE(parsed.input.path, QStringLiteral("unchanged"));
}

void MultiDocumentRenderTests::sourcePositionsAndNesting()
{
    const QString text = "α\r\n\r\n<markdown>\r\n# Heading\r\n<lines>line one\nline two</lines>\r\n"
                         "<include href=\"parts/a&amp;b.txt\"/>\r\n</markdown>";
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY2(
        SourceParser::parse({"chapters/test.txt", ObjectType::Text, text}, parsed, error),
        qPrintable(error.toString()));
    QCOMPARE(countIncludes(parsed.nodes), 1);
    const auto &markdown = parsed.nodes[1];
    QCOMPARE(markdown.kind, MarkupNode::Kind::Markdown);
    QCOMPARE(markdown.source.line, 3);
    const auto &include = markdown.children[3];
    QCOMPARE(include.kind, MarkupNode::Kind::Include);
    QCOMPARE(include.attributes.value("href"), QStringLiteral("parts/a&b.txt"));
    QCOMPARE(include.source.line, 7);
    QCOMPARE(include.source.offset, text.indexOf("<include"));
    auto candidate = compose("<markdown>\n# Heading\n\n<lines>one\ntwo</lines>\n</markdown>");
    QVERIFY(candidate->document->toPlainText().contains("one\ntwo"));
    int previousEnd = 0;
    for (const auto &mapping : candidate->mappings) {
        QCOMPARE(mapping.htmlOffset, previousEnd);
        QVERIFY(mapping.htmlLength > 0);
        QCOMPARE(mapping.source.path, QStringLiteral("chapter/main.txt"));
        previousEnd += mapping.htmlLength;
    }
    QCOMPARE(previousEnd, candidate->html.size());
    const QString deep = QString("<lines>").repeated(66) + "x" + QString("</lines>").repeated(66);
    QVERIFY(!SourceParser::parse({"deep.txt", ObjectType::Text, deep}, parsed, error));
    QVERIFY(error.message.contains("64"));
}

void MultiDocumentRenderTests::ordinaryHtmlAndCss()
{
    const QString html
        = "<html><head><style>p { color: #008000; } p.special { color: #660066; }</style></head>"
          "<body><h2 id=\"title\">Title</h2><p class=\"ordinary\">ordinary</p>"
          "<p class=\"special\">specific</p><p style=\"color: #000000\">inline</p>"
          "<p><a href=\"https://example.invalid/\" name=\"anchor\">Link</a><br>next</p>"
          "<ul><li>item</li></ul><table><tr><td>cell</td></tr></table>"
          "<custom-tag data-value=\"x\">unknown tag content</custom-tag></body></html>";
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY(
        Composer::compose(
            {"main.html", ObjectType::Html, html},
            SourceInput{"theme.css", ObjectType::Css, "p { color: #ff0000; }"},
            candidate,
            error,
            "p { color: #0000ff; }"));
    auto &document = *candidate->document;
    QCOMPARE(document.find("ordinary").charFormat().foreground().color(), QColor("#ff0000"));
    QCOMPARE(document.find("specific").charFormat().foreground().color(), QColor("#660066"));
    QCOMPARE(document.find("inline").charFormat().foreground().color(), QColor("#000000"));
    QCOMPARE(document.find("Title").block().blockFormat().headingLevel(), 2);
    QVERIFY(document.find("item").block().textList());
    QVERIFY(document.find("cell").currentTable());
    QCOMPARE(
        document.find("Link").charFormat().anchorHref(), QStringLiteral("https://example.invalid/"));
    QVERIFY(candidate->html.contains("<custom-tag data-value=\"x\">"));
    bool cssOrigin = false;
    for (const auto &mapping : candidate->mappings)
        cssOrigin |= mapping.source.path == "theme.css";
    QVERIFY(cssOrigin);
    auto ignored = compose(
        "<p style=\"made-up-property: strange\">usable</p>",
        ObjectType::Html,
        "p { unsupported-property: weird; }");
    QCOMPARE(ignored->document->toPlainText(), QStringLiteral("usable"));
    auto markdown = compose(
        "<markdown><p class=\"marked\">styled</p></markdown>",
        ObjectType::Text,
        ".marked { color: #123456; }");
    QCOMPARE(markdown->document->find("styled").charFormat().foreground().color(), QColor("#123456"));
}

void MultiDocumentRenderTests::cssRebuildsAndSourcePreservation()
{
    MultiDocumentSession session;
    const auto manifest = session.manifest();
    QString error;
    auto *text = session.objectSession(manifest.mainObjectId)->textDocument(error);
    QTextCursor cursor(text);
    cursor.insertText("Draft रामः\n\nAnother paragraph");
    auto *css = session.objectSession(manifest.styleSheetObjectId)->textDocument(error);
    QTextCursor style(css);
    style.select(QTextCursor::Document);
    style.insertText("p { color: #112233; }");
    const auto before = snapshot(session);
    const auto revision = session.revision();
    const auto undoSteps = text->availableUndoSteps();
    const auto cssSteps = css->availableUndoSteps();
    const auto dirty = session.isModified();
    cursor.setPosition(2);
    cursor.setPosition(8, QTextCursor::KeepAnchor);
    MultiDocument model;
    QVERIFY(session.snapshot(model, error));
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic diagnostic;
    QVERIFY2(Composer::compose(model, candidate, diagnostic), qPrintable(diagnostic.toString()));
    QCOMPARE(candidate->document->find("Draft").charFormat().foreground().color(), QColor("#112233"));
    QCOMPARE(snapshot(session), before);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(text->availableUndoSteps(), undoSteps);
    QCOMPARE(css->availableUndoSteps(), cssSteps);
    QCOMPARE(session.isModified(), dirty);
    QCOMPARE(cursor.anchor(), 2);
    QCOMPARE(cursor.position(), 8);
    QVERIFY(session.replaceObject(
        manifest.styleSheetObjectId, ObjectType::Css, "p { color: #445566; }", error));
    QVERIFY(session.snapshot(model, error));
    QVERIFY(Composer::compose(model, candidate, diagnostic));
    QCOMPARE(candidate->document->find("Draft").charFormat().foreground().color(), QColor("#445566"));
    QVERIFY(session.undoFileAction(error));
    QVERIFY(session.snapshot(model, error));
    QVERIFY(Composer::compose(model, candidate, diagnostic));
    QCOMPARE(candidate->document->find("Draft").charFormat().foreground().color(), QColor("#112233"));
    QCOMPARE(snapshot(session), before);
}

void MultiDocumentRenderTests::candidateFailurePreservesOutput()
{
    auto candidate = compose("last good");
    auto *previous = candidate.get();
    Diagnostic error;
    QVERIFY(
        !Composer::compose({"main.txt", ObjectType::Text, "<lines>missing"}, {}, candidate, error));
    QCOMPARE(candidate.get(), previous);
    QCOMPARE(candidate->document->toPlainText(), QStringLiteral("last good"));
    QVERIFY(!Composer::compose(
        {"main.txt", ObjectType::Text, "<include href=\"part.txt\">"}, {}, candidate, error));
    QCOMPARE(candidate.get(), previous);
    QVERIFY(error.message.contains("Include resolution"));
}

void MultiDocumentRenderTests::pendingResourcesCannotReadHostFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QImage image(73, 49, QImage::Format_ARGB32);
    image.fill(Qt::red);
    const auto path = directory.filePath("host.png");
    QVERIFY(image.save(path));
    const auto uri = QUrl::fromLocalFile(path).toString();
    auto candidate = compose(
        "<link rel=\"stylesheet\" type=\"text/css\" href=\"" + uri + "\"><img src=\"" + uri
            + "\">"
              "<img src=\"relative.png\"><img src=\"https://example.invalid/image.png\">",
        ObjectType::Html);
    auto &document = *candidate->document;
    document.setTextWidth(180);
    countLines(document);
    const auto loaded = document.resource(QTextDocument::ImageResource, uri).value<QImage>();
    document.resource(QTextDocument::ImageResource, QUrl("relative.png"));
    QCOMPARE(loaded.size(), QSize(1, 1));
    QCOMPARE(loaded.pixelColor(0, 0).alpha(), 0);
    QVERIFY(!document.unresolvedResources().isEmpty());
    bool relative = false;
    bool stylesheet = false;
    for (const auto &request : document.unresolvedResources()) {
        relative |= request.url.path() == "/chapter/relative.png";
        stylesheet |= request.type == QTextDocument::StyleSheetResource;
    }
    QVERIFY(relative);
    QVERIFY(stylesheet);
    auto markdown = compose(
        "<markdown>\n<link rel=\"stylesheet\" type=\"text/css\" href=\"theme.css\">\n\n"
        "text<br>next<img src=\"image.png\">end\n</markdown>");
    bool markdownStyle = false;
    for (const auto &request : markdown->document->unresolvedResources())
        markdownStyle |= request.type == QTextDocument::StyleSheetResource
                         && request.url.path() == "/chapter/theme.css";
    QVERIFY(markdownStyle);
    QVERIFY(markdown->document->toPlainText().contains("text\nnext"));
    QVERIFY(markdown->document->toPlainText().endsWith("end"));
}

void MultiDocumentRenderTests::snapshotErrors_data()
{
    QTest::addColumn<bool>("css");
    QTest::newRow("invalid-text-utf8") << false;
    QTest::newRow("invalid-css-utf8") << true;
}

void MultiDocumentRenderTests::snapshotErrors()
{
    QFETCH(bool, css);
    MultiDocumentSession session;
    const auto manifest = session.manifest();
    QString error;
    QVERIFY(session.replaceObject(
        css ? manifest.styleSheetObjectId : manifest.mainObjectId,
        css ? ObjectType::Css : ObjectType::Text,
        QByteArray("\xff", 1),
        error));
    MultiDocument model;
    QVERIFY(session.snapshot(model, error));
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic diagnostic;
    QVERIFY(!Composer::compose(model, candidate, diagnostic));
    QVERIFY(!candidate);
    QCOMPARE(diagnostic.source.path, css ? QStringLiteral("style.css") : QStringLiteral("main.txt"));
    QVERIFY(diagnostic.message.contains("UTF-8"));
}

void MultiDocumentRenderTests::languageScreenshot()
{
    auto candidate = compose(
        "<h1>MultiDocument — M07</h1>\n"
        "Ein einfacher Absatz mit <b>HTML</b>. Ein einzelner\nZeilenumbruch bleibt Leerraum.\n\n"
        "वसुधैव कुटुम्बकम्।\n\n"
        "<lines class=\"verse\">\nErste Verszeile\nZweite Verszeile\n</lines>\n\n"
        "<markdown>\n## Markdown ausdrücklich markiert\n\n"
        "- Ein Listeneintrag\n- Eintrag mit **Hervorhebung**\n\n"
        "| Wort | Bedeutung |\n|---|---|\n| loka | Welt |\n\n"
        "</markdown>\n<pre><include href=\"nur-ein-beispiel.txt\"></pre>",
        ObjectType::Text,
        "body { font-family: sans-serif; color: #263747; }"
        "h1 { color: #315d7a; } .devanagari { color: #8b431b; font-size: 20pt; }"
        ".verse { color: #315d7a; } table { border-color: #aaa; }");
    candidate->document->setTextWidth(700);
    const auto height = int(candidate->document->size().height()) + 32;
    QImage image(732, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.translate(16, 16);
    candidate->document->drawContents(&painter);
    painter.end();
    QVERIFY(image.save("toylisp-multidocument-language.png"));
}

QTEST_MAIN(MultiDocumentRenderTests)
