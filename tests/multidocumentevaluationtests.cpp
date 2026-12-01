#include "multidocumentevaluationtests.h"

#include "multidocument/multidocumentsession.h"
#include "multidocument/render/toylispsourceextension_p.h"
#include "multidocument/sanskrit/profile.h"
#include <QAbstractTextDocumentLayout>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextLayout>
#include <QTextTable>

using namespace multidocument;
using namespace multidocument::render;

std::unique_ptr<RenderCandidate> MultiDocumentEvaluationTests::compose(
    const QString &source, const QString &css)
{
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    std::optional<SourceInput> style;
    if (!css.isNull())
        style = SourceInput{"style.css", ObjectType::Css, css};
    if (!Composer::compose(
            {"notes.txt", ObjectType::Text, source},
            style,
            candidate,
            error,
            toylisp::SanskritProfile::rendering()))
        qFatal("%s", qPrintable(error.toString()));
    return candidate;
}

QString MultiDocumentEvaluationTests::fixture(const QString &name)
{
    const auto path
        = QTest::qFindTestData(qPrintable("fixtures/multidocument/" + name), __FILE__, __LINE__);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot read verse fixture");
    return QString::fromUtf8(file.readAll());
}

const MarkupNode *MultiDocumentEvaluationTests::evaluation(const QVector<MarkupNode> &nodes)
{
    for (const auto &node : nodes) {
        const auto *content = dynamic_cast<const StoredEvaluationContent *>(node.extension.get());
        if (node.kind == MarkupNode::Kind::Extension && content)
            return &node;
        if (const auto *nested = evaluation(node.children))
            return nested;
    }
    return nullptr;
}

void MultiDocumentEvaluationTests::completeBlocks_data()
{
    QTest::addColumn<QString>("separator");
    QTest::newRow("lf") << "\n";
    QTest::newRow("crlf") << "\r\n";
    QTest::newRow("cr") << "\r";
    QTest::newRow("soft-break") << QString(QChar::LineSeparator);
    QTest::newRow("paragraph-break") << QString(QChar::ParagraphSeparator);
}

void MultiDocumentEvaluationTests::completeBlocks()
{
    QFETCH(QString, separator);
    const QString text = QString("Before\n\n>>\n  input < x & y\n==arith\n  42\nnext\n\n##\n\nAfter")
                             .replace("\n", separator);
    ParsedSource source;
    Diagnostic error;
    QVERIFY(
        SourceParser::parse(
            {"notes.txt", ObjectType::Text, text},
            source,
            error,
            toylisp::SanskritProfile::rendering().sourceExtensions));
    const auto *node = evaluation(source.nodes);
    QVERIFY(node);
    QCOMPARE(node->source.offset, text.indexOf(">>"));
    const auto &stored
        = dynamic_cast<const StoredEvaluationContent *>(node->extension.get())->value();
    QCOMPARE(stored.input, QStringLiteral("  input < x & y"));
    QCOMPARE(stored.output, "  42" + separator + "next" + separator);
    QCOMPARE(stored.evaluator, QStringLiteral("arith"));
    QCOMPARE(stored.outputSource.offset, text.indexOf("  42"));
    auto candidate = compose(text);
    const auto plain = candidate->document->toPlainText();
    QVERIFY2(plain.contains("  input < x & y"), qPrintable(plain));
    QVERIFY2(plain.contains("  42\nnext"), qPrintable(plain));
    QVERIFY(plain.contains("Before"));
    QVERIFY(plain.endsWith("After"));
    QVERIFY(!plain.contains("==arith"));
    QVERIFY(!plain.contains(">>"));
    QVERIFY(!plain.contains("##"));
}

void MultiDocumentEvaluationTests::incompleteAndNextInput()
{
    const QString text = "Before\n\n>>\nfirst\n==arith\nunfinished result\n"
                         ">>\nsecond\n==unknown\nsaved result\n##\n\nAfter";
    auto candidate = compose(text);
    const auto plain = candidate->document->toPlainText();
    QVERIFY(plain.contains(">>"));
    QVERIFY(plain.contains("==arith"));
    QVERIFY(plain.contains("unfinished result"));
    QVERIFY(plain.contains("second"));
    QVERIFY(plain.contains("saved result"));
    QVERIFY(!plain.contains("==unknown"));
    QVERIFY(plain.endsWith("After"));
    auto unfinished = compose(">>\ninput\n==macro\nlast output\n\nFollowing paragraph");
    QVERIFY(unfinished->document->toPlainText().contains("==macro"));
    QVERIFY(unfinished->document->toPlainText().contains("Following paragraph"));
    auto empty = compose(">>\ninput\n==\n##");
    QCOMPARE(empty->document->toPlainText().trimmed(), QStringLiteral("input"));
}

void MultiDocumentEvaluationTests::codeContexts_data()
{
    QTest::addColumn<QString>("text");
    const QString block = ">>\nexample\n==macro\nPadapāṭha: रामः\nGrammatik: rāmaḥ (_)\n##";
    const auto tick = QString(3, QChar(0x60));
    QTest::newRow("html-pre") << "<pre>\n" + block + "\n</pre>";
    QTest::newRow("html-code") << "<code>\n" + block + "\n</code>";
    QTest::newRow("markdown-fence")
        << "<markdown>\n" + tick + "\n" + block + "\n" + tick + "\n</markdown>";
    QTest::newRow("markdown-indent")
        << "<markdown>\n    " + QString(block).replace("\n", "\n    ") + "\n</markdown>";
    QTest::newRow("markdown-inline")
        << "<markdown>" + QString(QChar(0x60)) + "\n" + block + "\n" + QChar(0x60) + "</markdown>";
    QTest::newRow("comment") << "<!--\n" + block + "\n-->";
    QTest::newRow("attribute") << "<span title='\n" + block + "\n'>attribute</span>";
}

void MultiDocumentEvaluationTests::codeContexts()
{
    QFETCH(QString, text);
    ParsedSource source;
    Diagnostic error;
    QVERIFY2(
        SourceParser::parse(
            {"code.txt", ObjectType::Text, text},
            source,
            error,
            toylisp::SanskritProfile::rendering().sourceExtensions),
        qPrintable(error.toString()));
    QVERIFY(!evaluation(source.nodes));
    auto candidate = compose(text);
    QVERIFY(!candidate->html.contains("class=\"evaluation\""));
    if (!text.startsWith("<!--") && !text.startsWith("<span"))
        QVERIFY(candidate->document->toPlainText().contains("==macro"));
}

void MultiDocumentEvaluationTests::producerFixtures_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("words");
    QTest::addColumn<int>("rows");
    QTest::addColumn<QString>("meaning");
    QTest::newRow("legacy-cpp") << "verse-cpp.txt" << 7 << 7 << "No usable MW gloss";
    QTest::newRow("python-pwg") << "verse-python-pwg.txt" << 4 << 1
                                << "erster Sinn; nähere Bestimmung; zweiter Sinn …";
    QTest::newRow("python-mw") << "verse-python-mw.txt" << 2 << 2
                               << "first sense; qualification within that sense; second sense …";
}

void MultiDocumentEvaluationTests::producerFixtures()
{
    QFETCH(QString, name);
    QFETCH(int, words);
    QFETCH(int, rows);
    QFETCH(QString, meaning);
    const auto source = fixture(name);
    auto candidate = compose(source);
    const auto plain = candidate->document->toPlainText();
    QVERIFY(!plain.contains("==macro"));
    QVERIFY(!plain.contains("==sanskrit-verse"));
    QVERIFY(!plain.contains(">>"));
    QVERIFY(!plain.contains("##"));
    QCOMPARE(candidate->html.count("class=\"verse-word devanagari\""), words);
    auto *table = candidate->document->find("Bedeutungen").currentTable();
    QVERIFY(table);
    QCOMPARE(table->columns(), 3);
    QCOMPARE(table->rows(), rows + 1);
    QVERIFY(plain.contains(meaning));
    QVERIFY(!candidate->document->find(QString::fromUtf8("Padapāṭha:")).currentTable());
    QVERIFY(!candidate->document->find("Grammatik:").currentTable());
    if (name == "verse-python-pwg.txt") {
        QVERIFY(plain.contains("No usable dictionary headword for: एव"));
        QVERIFY(plain.contains("recorded dictionary failure"));
        QVERIFY(plain.contains("Unusual remaining text: do not discard."));
        QVERIFY(plain.contains("rāmam"));
        QVERIFY(plain.contains("eva (_)"));
    }
    if (name == "verse-cpp.txt") {
        QVERIFY(plain.contains("Dharmamitra: recorded analysis"));
        QVERIFY(plain.contains("HTTP 500"));
        QVERIFY(plain.contains("Unspecified"));
    }
}

void MultiDocumentEvaluationTests::partialAndUnknownLines()
{
    const QString source = ">>\ninput\n==macro\nPadapāṭha: रामः | एव\n"
                           "Grammatik: rāmaḥ () | token without parentheses\n"
                           "MW-Einträge:\n  राम (rāma): one; two; three\n"
                           "  a row whose structure is unknown: retain all of it\n"
                           "  एव (eva): four; five\nLookup incomplete:\n"
                           "  राम (diagnostic): not a dictionary row\n##";
    auto candidate = compose(source);
    const auto plain = candidate->document->toPlainText();
    QVERIFY(plain.contains("rāmaḥ ()"));
    QVERIFY(plain.contains("token without parentheses"));
    QVERIFY(plain.contains("one; two; three"));
    QVERIFY(plain.contains("four; five"));
    QVERIFY(plain.contains("a row whose structure is unknown: retain all of it"));
    QVERIFY(plain.contains("राम (diagnostic): not a dictionary row"));
    auto partial = compose(
        ">>\ninput\n==macro\nPadapāṭha: रामः\nGrammatik: rāmaḥ (_)\n"
        "No dictionary available.\n##");
    QVERIFY(!partial->document->find("Bedeutungen").currentTable());
    QVERIFY(partial->document->toPlainText().contains("No dictionary available."));
    auto unknown = compose(">>\ninput\n==macro\nPadapāṭha: unusual-only-header\nunknown result\n##");
    QVERIFY(unknown->html.contains("evaluation-output"));
    QVERIFY(unknown->document->toPlainText().contains("unknown result"));
}

void MultiDocumentEvaluationTests::literalPayloadAndResources()
{
    MultiDocumentSession session;
    QString error;
    auto *document = session.objectSession(session.manifest().mainObjectId)->textDocument(error);
    const QString source = ">>\n<include href='missing-input'>\n==macro\n"
                           "Padapāṭha: रामः\nGrammatik: rāmaḥ (Unspecified)\nMW-Einträge:\n"
                           "  राम (rāma): <img src='missing-output'>; & untouched <lines>\n##";
    QTextCursor(document).insertText(source);
    MultiDocument model;
    QVERIFY(session.snapshot(model, error));
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic diagnostic;
    QVERIFY2(
        Composer::compose(model, candidate, diagnostic, {}, toylisp::SanskritProfile::rendering()),
        qPrintable(diagnostic.toString()));
    QVERIFY(candidate->packageValidated);
    QVERIFY(candidate->document->toPlainText().contains("<include href='missing-input'>"));
    QVERIFY(candidate->document->toPlainText().contains(
        "<img src='missing-output'>; & untouched <lines>"));
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
    for (const auto &ref : candidate->references)
        QVERIFY(ref.kind == ReferenceKind::StyleSheet);
    QCOMPARE(document->toPlainText(), source);
}

void MultiDocumentEvaluationTests::independentWrappingAndCss()
{
    const QString pada = QString::fromUtf8("रामः | ").repeated(15) + QString::fromUtf8("एव");
    const QString grammar = QString("rāmaḥ (Nom.Sg.m, Mood=unknown) | ").repeated(15) + "eva (_)";
    auto candidate = compose(
        ">>\ninput\n==macro\nPadapāṭha: " + pada + "\nGrammatik: " + grammar + "\n##",
        ".verse-grammar-tags { color: #cc2244; }"
        ".verse-iast { color: #123456; }");
    auto &document = *candidate->document;
    document.setTextWidth(1300);
    document.documentLayout()->documentSize();
    auto padaBlock = document.find(QString::fromUtf8("Padapāṭha:")).block();
    auto grammarBlock = document.find("Grammatik:").block();
    const auto widePada = padaBlock.layout()->lineCount();
    const auto wideGrammar = grammarBlock.layout()->lineCount();
    document.setTextWidth(230);
    document.documentLayout()->documentSize();
    QVERIFY(padaBlock.layout()->lineCount() > widePada);
    QVERIFY(grammarBlock.layout()->lineCount() > wideGrammar);
    QVERIFY(padaBlock != grammarBlock);
    QCOMPARE(document.find("Nom.Sg.m").charFormat().foreground().color(), QColor("#cc2244"));
    QCOMPARE(document.find("rāmaḥ").charFormat().foreground().color(), QColor("#123456"));
}

void MultiDocumentEvaluationTests::includesAndSessionPreservation()
{
    MultiDocumentSession session;
    QString error;
    QStringList ids;
    const auto source = fixture("verse-python-pwg.txt");
    QVERIFY(
        session.importObjects({{"parts/verse.txt", ObjectType::Text, source.toUtf8()}}, ids, error));
    auto *child = session.objectSession(ids.first())->textDocument(error);
    auto *main = session.objectSession(session.manifest().mainObjectId)->textDocument(error);
    QTextCursor(main).insertText("<include href='parts/verse.txt'>");
    QTextCursor cursor(child);
    cursor.setPosition(5);
    cursor.setPosition(12, QTextCursor::KeepAnchor);
    const auto undo = child->availableUndoSteps();
    const auto revision = session.revision();
    const auto dirty = session.isModified();
    MultiDocument model;
    QVERIFY(session.snapshot(model, error));
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic diagnostic;
    QVERIFY(
        Composer::compose(model, candidate, diagnostic, {}, toylisp::SanskritProfile::rendering()));
    QCOMPARE(child->toPlainText(), source);
    QCOMPARE(child->availableUndoSteps(), undo);
    QCOMPARE(cursor.anchor(), 5);
    QCOMPARE(cursor.position(), 12);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(session.isModified(), dirty);
    bool childOrigin = false;
    for (const auto &mapping : candidate->mappings)
        childOrigin |= mapping.source.path == "parts/verse.txt";
    QVERIFY(childOrigin);
    auto markdown = compose("<markdown>\n" + source + "\n</markdown>");
    QVERIFY(markdown->document->find("Bedeutungen").currentTable());
    QVERIFY(markdown->document->toPlainText().contains("Unusual remaining text"));
}

void MultiDocumentEvaluationTests::renderingProbe()
{
    auto candidate = compose(
        "<h1>Gespeicherte Versanalyse — M09</h1>\n" + fixture("verse-python-pwg.txt"));
    candidate->document->setTextWidth(900);
    QImage image(
        932, int(candidate->document->size().height()) + 32, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.translate(16, 16);
    candidate->document->drawContents(&painter);
    painter.end();
    QVERIFY(image.save("toylisp-multidocument-evaluation.png"));
}

void MultiDocumentEvaluationTests::htmlAndMultipleBlocks()
{
    const QString source = "<html><body><h1>Title</h1>\n>>\nfirst input\n==arith\n5\n##\n"
                           + fixture("verse-python-mw.txt") + "\n<p>After</p></body></html>";
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY(
        Composer::compose(
            {"main.html", ObjectType::Html, source},
            {},
            candidate,
            error,
            toylisp::SanskritProfile::rendering()));
    QCOMPARE(candidate->html.count("class=\"evaluation\""), 2);
    const auto plain = candidate->document->toPlainText();
    QVERIFY(plain.contains("first input"));
    QVERIFY(plain.contains("5"));
    QVERIFY(plain.contains("tatpuruṣa"));
    QVERIFY(plain.endsWith("After"));
    QVERIFY(!plain.contains("==arith"));
    QVERIFY(!plain.contains("==macro"));
    auto *table = candidate->document->find("Bedeutungen").currentTable();
    QVERIFY(table);
    QCOMPARE(table->rows(), 3);
}

void MultiDocumentEvaluationTests::longMeaningsAndFailedLookup()
{
    const auto meaning
        = QString::fromUtf8("Bedeutung; nähere Erklärung; अर्थः & <tag> ").repeated(300)
          + "Final meaning.";
    auto candidate = compose(
        ">>\ninput\n==macro\nPadapāṭha: रामः\nGrammatik: rāmaḥ (_)\n"
        "MW-Einträge:\n  राम (rāma): "
        + meaning + "\n##");
    QVERIFY(candidate->document->toPlainText().contains(meaning));
    auto *table = candidate->document->find("Bedeutungen").currentTable();
    QVERIFY(table);
    QCOMPARE(table->rows(), 2);
    candidate = compose(
        ">>\ninput\n==sanskrit-verse\nHTTP 500: <provider unavailable>\n"
        "Unknown analysis result\n##");
    const auto plain = candidate->document->toPlainText();
    QVERIFY(plain.contains("HTTP 500: <provider unavailable>"));
    QVERIFY(plain.contains("Unknown analysis result"));
    QVERIFY(!candidate->document->find("Bedeutungen").currentTable());
    QVERIFY(!plain.contains("==sanskrit-verse"));
}

void MultiDocumentEvaluationTests::bareVerseOutput()
{
    ParsedSource parsed;
    Diagnostic error;
    QVERIFY(
        SourceParser::parse(
            {"recorded.txt", ObjectType::Text, fixture("verse-python-pwg.txt")},
            parsed,
            error,
            toylisp::SanskritProfile::rendering().sourceExtensions));
    const auto *stored = evaluation(parsed.nodes);
    QVERIFY(stored);
    const auto bare
        = dynamic_cast<const StoredEvaluationContent *>(stored->extension.get())->value().output;
    auto candidate = compose("Before\n\n" + bare + "\n\nAfter");
    const auto plain = candidate->document->toPlainText();
    QVERIFY(plain.startsWith("Before"));
    QVERIFY(plain.endsWith("After"));
    QVERIFY(candidate->document->find("Bedeutungen").currentTable());
    QVERIFY(plain.contains("Unusual remaining text"));
    QVERIFY(!candidate->html.contains("evaluation-input"));
    candidate = compose("<markdown>\n" + bare + "\n</markdown>\n<h2>After</h2>");
    QVERIFY(candidate->document->find("Bedeutungen").currentTable());
    QCOMPARE(candidate->document->find("After").block().blockFormat().headingLevel(), 2);
    candidate = compose("<markdown>\n" + bare + "</markdown>\n<h2>After</h2>");
    QVERIFY(candidate->document->find("Bedeutungen").currentTable());
    QCOMPARE(candidate->document->find("After").block().blockFormat().headingLevel(), 2);
    candidate = compose("<markdown>\n" + bare + "\n## After\n</markdown>");
    QVERIFY(candidate->document->find("Bedeutungen").currentTable());
    QCOMPARE(candidate->document->find("After").block().blockFormat().headingLevel(), 2);
    candidate = compose("<pre>\n" + bare + "\n</pre>");
    QVERIFY(!candidate->document->find("Bedeutungen").currentTable());
    QVERIFY(candidate->document->toPlainText().contains("PWG-Einträge:"));
    const auto tick = QString(3, QChar(0x60));
    candidate = compose("<markdown>\n" + tick + "\n" + bare + "\n" + tick + "\n</markdown>");
    QVERIFY(!candidate->document->find("Bedeutungen").currentTable());
}

QTEST_MAIN(MultiDocumentEvaluationTests)
