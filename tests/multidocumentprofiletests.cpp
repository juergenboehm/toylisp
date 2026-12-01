#include "multidocumentprofiletests.h"

#include "multidocument/multidocumentsession.h"
#include "multidocument/sourceparser.h"
#include "multidocument/render/toylisprenderer.h"
#include "multidocument/render/toylispsourceextension.h"
#include "multidocument/sanskrit/profile.h"
#include <QColor>
#include <QFile>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextTable>

using namespace multidocument;
using namespace multidocument::render;

QStringList ProfileTestClassifier::classes(const QString &visibleText) const
{
    observed.append(visibleText);
    return {"custom", "quoted\"<&"};
}

std::optional<QString> ProfileTestOutputRenderer::render(const QString &output) const
{
    if (!output.startsWith("special:"))
        return std::nullopt;
    return "<p class=\"custom-output\">" + output.mid(8).toHtmlEscaped() + "</p>";
}

MultiDocument MultiDocumentProfileTests::document(const QString &text, ObjectType type)
{
    auto initial = toylisp::SanskritProfile::documentTemplate();
    initial.objects[0].data = text.toUtf8();
    initial.objects[0].type = type;
    MultiDocument result;
    QString error;
    if (!MultiDocument::create(initial, result, error))
        qFatal("%s", qPrintable(error));
    return result;
}

std::unique_ptr<RenderResult> MultiDocumentProfileTests::render(
    const Renderer &renderer, const MultiDocument &snapshot)
{
    std::unique_ptr<RenderResult> result;
    Diagnostic error;
    if (!renderer.render({snapshot, {}}, result, error))
        qFatal("%s", qPrintable(error.toString()));
    return result;
}

QString MultiDocumentProfileTests::fixture(const QString &name)
{
    const auto path
        = QTest::qFindTestData(qPrintable("fixtures/multidocument/" + name), __FILE__, __LINE__);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot read report fixture");
    return QString::fromUtf8(file.readAll());
}

void MultiDocumentProfileTests::initialPolicy()
{
    const MultiDocument neutral;
    const auto first = toylisp::SanskritProfile::newDocument();
    const auto second = toylisp::SanskritProfile::newDocument();
    QVERIFY(!neutral.object(neutral.styleSheetObjectId())->data.contains("devanagari"));
    QCOMPARE(
        first.object(first.styleSheetObjectId())->data,
        QByteArray(
            "body { font-family: sans-serif; }\n"
            "p { margin-top: 6px; margin-bottom: 6px; }\n"
            ".devanagari { font-size: 18pt; }\n"));
    QCOMPARE(first.object(first.mainObjectId())->data, QByteArray());
    QCOMPARE(first.objects().size(), 2);
    QVERIFY(first.id() != second.id());
    QVERIFY(first.mainObjectId() != second.mainObjectId());
    MultiDocumentSession session(first);
    QVERIFY(session.isModified());
    QVERIFY(session.filePath().isEmpty());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.canRedoFileAction());
}

void MultiDocumentProfileTests::paragraphPolicy_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("classified");
    QTest::newRow("virama") << "कुटुम्बकम्" << true;
    QTest::newRow("vowels-and-neutral") << "दूरतस्। भूः १२, 42!" << true;
    QTest::newRow("markup") << "<span class='english-name'>रामः</span> — 7" << true;
    QTest::newRow("entity") << "&#x0930;&#x093e;&#x092e;&#x0903;" << true;
    QTest::newRow("mixed") << "रामः rāmaḥ" << false;
    QTest::newRow("greek-entity") << "रामः &alpha;" << false;
    QTest::newRow("punctuation") << "। ॥ १२ 42 !?" << false;
    QTest::newRow("supplementary-letter") << QString::fromUtf8("रामः 𐐀") << false;
}

void MultiDocumentProfileTests::paragraphPolicy()
{
    QFETCH(QString, text);
    QFETCH(bool, classified);
    const auto snapshot = document(text);
    const auto generic = render(HtmlRenderer(), snapshot);
    const auto rich = render(ToyLispRenderer(), snapshot);
    QVERIFY(!generic->html().contains("<p class=\"devanagari\">"));
    QCOMPARE(rich->html().contains("<p class=\"devanagari\">"), classified);
    QCOMPARE(generic->document()->toPlainText(), rich->document()->toPlainText());
    if (classified)
        QCOMPARE(rich->document()->begin().begin().fragment().charFormat().fontPointSize(), 18.0);
}

void MultiDocumentProfileTests::explicitMarkupAndIncludes()
{
    const ToyLispRenderer renderer;
    auto snapshot = document("<p>रामः</p>", ObjectType::Html);
    auto result = render(renderer, snapshot);
    QVERIFY(!result->html().contains("class=\"devanagari\""));
    snapshot = document("<p>रामः</p><lines>रामः</lines><markdown>रामः</markdown>");
    result = render(renderer, snapshot);
    QVERIFY(!result->html().contains("class=\"devanagari\""));
    snapshot = document("<include href='parts/verse.txt'>");
    QString id, error;
    QVERIFY(
        snapshot.addObject("parts/verse.txt", ObjectType::Text, QString("रामः").toUtf8(), id, error));
    result = render(renderer, snapshot);
    QVERIFY(result->html().contains("<p class=\"devanagari\">"));
    bool original = false;
    for (const auto &mapping : result->sourceMappings())
        original |= mapping.source.path == "parts/verse.txt";
    QVERIFY(original);
}

void MultiDocumentProfileTests::storedReports_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("cpp") << "verse-cpp.txt";
    QTest::newRow("python-pwg") << "verse-python-pwg.txt";
    QTest::newRow("python-mw") << "verse-python-mw.txt";
}

void MultiDocumentProfileTests::storedReports()
{
    const auto neutralProfile = RenderProfile{};
    const auto syntaxOnly = RenderProfile{toyLispSourceExtensions()};
    const auto sanskritProfile = toylisp::SanskritProfile::rendering();
    QFETCH(QString, name);
    const auto source = fixture(name);
    const auto snapshot = document(source);
    auto generic = render(HtmlRenderer(neutralProfile), snapshot);
    auto syntax = render(HtmlRenderer(syntaxOnly), snapshot);
    auto rich = render(HtmlRenderer(sanskritProfile), snapshot);
    QVERIFY(generic->document()->toPlainText().contains("=="));
    QVERIFY(!syntax->document()->toPlainText().contains("=="));
    QVERIFY(syntax->html().contains("class=\"evaluation-output\""));
    QVERIFY(!syntax->document()->find("Bedeutungen").currentTable());
    QVERIFY(rich->document()->find("Bedeutungen").currentTable());
    QCOMPARE(rich->document()->find("Bedeutungen").currentTable()->columns(), 3);
    QVERIFY(!rich->document()->toPlainText().contains("=="));
    QCOMPARE(snapshot.object(snapshot.mainObjectId())->data, source.toUtf8());
}

void MultiDocumentProfileTests::bareReportsAndLiteralData_data()
{
    QTest::addColumn<QString>("separator");
    QTest::newRow("lf") << "\n";
    QTest::newRow("crlf") << "\r\n";
    QTest::newRow("cr") << "\r";
    QTest::newRow("unicode-line") << QString(QChar::LineSeparator);
    QTest::newRow("unicode-paragraph") << QString(QChar::ParagraphSeparator);
}

void MultiDocumentProfileTests::bareReportsAndLiteralData()
{
    QFETCH(QString, separator);
    const auto saved = fixture("verse-python-pwg.txt");
    const auto start = saved.indexOf(QString::fromUtf8("Padapāṭha:"));
    const auto end = saved.lastIndexOf("\n##");
    QVERIFY(start >= 0 && end > start);
    const auto report = saved.mid(start, end - start);
    const auto source = QString("Before\n\n<markdown>\n" + report + "</markdown>\n\nAfter")
                            .replace("\n", separator);
    const auto snapshot = document(source);
    auto syntax = render(HtmlRenderer(RenderProfile{toyLispSourceExtensions()}), snapshot);
    auto rich = render(ToyLispRenderer(), snapshot);
    QVERIFY(!syntax->html().contains("verse-result"));
    const auto unwrapped
        = render(ToyLispRenderer(), document(QString(report).replace("\n", separator)));
    QVERIFY(unwrapped->html().contains("class=\"verse-result\""));
    QVERIFY(rich->document()->find("Bedeutungen").currentTable());
    QVERIFY(rich->document()->toPlainText().contains("After"));
    const auto literal = document(
        ">>\n<include href='missing-input'>\n==macro\n"
        "Padapāṭha: रामः\nGrammatik: rāmaḥ (_)\nMW-Einträge:\n"
        "  राम (rāma): <img src='missing-output'>; & untouched\n##");
    rich = render(ToyLispRenderer(), literal);
    QVERIFY(rich->document()->toPlainText().contains("<include href='missing-input'>"));
    QVERIFY(rich->document()->toPlainText().contains("<img src='missing-output'>; & untouched"));
}

void MultiDocumentProfileTests::customClassifierAndLifetime()
{
    std::unique_ptr<RenderResult> result;
    std::weak_ptr<const ParagraphClassifier> lifetime;
    {
        auto classifier = std::make_shared<ProfileTestClassifier>();
        lifetime = classifier;
        RenderProfile profile;
        profile.paragraphClassifier = classifier;
        profile.baseStyleSheet = ".custom { color: #123456; }";
        const HtmlRenderer renderer(profile);
        result = render(renderer, document("<span title='attribute'>A &amp; B</span>"));
        QCOMPARE(classifier->observed, QStringList{"A & B"});
        QVERIFY(result->html().contains("<p class=\"custom quoted&quot;&lt;&amp;\">"));
        QCOMPARE(
            result->document()->find("A & B").charFormat().foreground().color(), QColor("#123456"));
    }
    QVERIFY(lifetime.expired());
    QCOMPARE(result->document()->toPlainText(), QStringLiteral("A & B"));
}

void MultiDocumentProfileTests::customOutputFormatter()
{
    ParsedSource parsed;
    Diagnostic error;
    std::weak_ptr<const EvaluationOutputRenderer> lifetime;
    {
        auto formatter = std::make_shared<ProfileTestOutputRenderer>();
        lifetime = formatter;
        const SourceExtensions extensions{std::make_shared<ToyLispSourceExtension>(formatter)};
        QVERIFY(
            SourceParser::parse(
                {"main.txt",
                 ObjectType::Text,
                 ">>\ninput\n==macro\nspecial:<include href='missing'>\n##"},
                parsed,
                error,
                extensions));
    }
    QVERIFY(!lifetime.expired());
    QVERIFY(parsed.nodes.first().extension);
    QString html;
    QVERIFY(parsed.nodes.first().extension->render(html, error));
    QVERIFY(html.contains("class=\"custom-output\""));
    QVERIFY(html.contains("&lt;include href='missing'&gt;"));
    parsed = {};
    QVERIFY(lifetime.expired());
    RenderProfile profile;
    profile.sourceExtensions = {
        std::make_shared<ToyLispSourceExtension>(std::make_shared<ProfileTestOutputRenderer>())};
    auto result = render(HtmlRenderer(profile), document(">>\ninput\n==macro\nunknown <tag>\n##"));
    QVERIFY(result->html().contains("class=\"evaluation-output\""));
    QVERIFY(result->document()->toPlainText().contains("unknown <tag>"));
    QVERIFY(!result->html().contains("custom-output"));
}

void MultiDocumentProfileTests::archivePolicyAndSourcePreservation()
{
    auto initial = MultiDocument::plainTextTemplate();
    const auto source = fixture("verse-python-mw.txt");
    const QByteArray css = "/* old archive */\n.devanagari { font-size: 23pt; }\n"
                           ".verse-iast { color: #123456; }\n";
    initial.objects[0].data = source.toUtf8();
    initial.objects[1].data = css;
    MultiDocument old;
    QString error;
    QVERIFY(MultiDocument::create(initial, old, error));
    QTemporaryDir directory;
    const auto path = directory.filePath("existing.zip");
    const ArchiveStore store;
    QVERIFY(store.save(path, old, error));
    MultiDocumentSession session(toylisp::SanskritProfile::newDocument());
    QVERIFY(session.load(path, store, error));
    const auto text = session.objectSession(session.manifest().mainObjectId);
    auto *sourceDocument = text->textDocument(error);
    const auto revision = session.revision();
    QTextCursor cursor(sourceDocument);
    cursor.setPosition(3);
    cursor.setPosition(9, QTextCursor::KeepAnchor);
    const auto undo = sourceDocument->availableUndoSteps();
    MultiDocument snapshot;
    QVERIFY(session.snapshot(snapshot, error));
    auto result = render(ToyLispRenderer(), snapshot);
    QVERIFY(result->document()->find("Bedeutungen").currentTable());
    const auto grammar = result->document()->find("Grammatik:");
    QCOMPARE(
        result->document()->find("tatpuruṣa", grammar).charFormat().foreground().color(),
        QColor("#123456"));
    QCOMPARE(sourceDocument->toPlainText(), source);
    QCOMPARE(sourceDocument->availableUndoSteps(), undo);
    QCOMPARE(cursor.anchor(), 3);
    QCOMPARE(cursor.position(), 9);
    QCOMPARE(session.revision(), revision);
    QVERIFY(!session.isModified());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(session.save(path, store, error));
    MultiDocument reopened;
    QVERIFY(store.load(path, reopened, error));
    QCOMPARE(reopened.id(), old.id());
    for (const auto &object : old.objects()) {
        const auto *actual = reopened.object(object.metadata.id);
        QVERIFY(actual);
        QCOMPARE(actual->metadata.path, object.metadata.path);
        QCOMPARE(actual->metadata.type, object.metadata.type);
        QCOMPARE(actual->data, object.data);
    }
}

QTEST_MAIN(MultiDocumentProfileTests)
