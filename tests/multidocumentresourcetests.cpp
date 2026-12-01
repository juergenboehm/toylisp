#include "multidocumentresourcetests.h"
#include "../libs/multidocument/tests/cmake/consumer/testsourceextension.h"
#include "multidocument/render/toylisprenderer.h"

#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QPainter>
#include <QPointer>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QUuid>

using namespace multidocument;
using namespace multidocument::render;

void MultiDocumentResourceTests::sourceExtensionsAndResourcePreflight()
{
    const auto model = bundle(
        {{"main.txt", ObjectType::Text, "<include href='parts/child.txt'>"},
         {"parts/child.txt", ObjectType::Text, "@@demo"},
         {"parts/picture.png", ObjectType::Image, png(Qt::red)},
         {"style.css", ObjectType::Css, ".custom { color: #bb2244; }"}},
        "main.txt",
        "style.css");
    auto extension = std::make_shared<FixtureSourceExtension>();
    extension->html = "<p class='custom'>Custom fragment</p><img src='picture.png'>"
                      "<a href='child.txt'>Child</a>"
                      "<include href='missing.txt'><markdown>@@demo</markdown>";
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY2(
        Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}),
        qPrintable(error.toString()));
    QVERIFY(candidate->packageValidated);
    QCOMPARE(extension->probe->preparedPaths, QStringList({"main.txt", "parts/child.txt"}));
    QCOMPARE(
        candidate->document->find("Custom fragment").charFormat().foreground().color(),
        QColor("#bb2244"));
    QCOMPARE(images(*candidate->document).size(), 1);
    const auto imageUrl = QUrl(images(*candidate->document).first().name());
    QCOMPARE(imageColor(*candidate->document, imageUrl), QColor(Qt::red));
    QVERIFY(candidate->document->toPlainText().contains("@@demo"));
    bool imageOrigin = false;
    bool linkOrigin = false;
    for (const auto &reference : candidate->references) {
        if (reference.kind == ReferenceKind::Image) {
            QCOMPARE(reference.source.path, QStringLiteral("parts/child.txt"));
            QCOMPARE(reference.path, QStringLiteral("parts/picture.png"));
            imageOrigin = true;
        }
        if (reference.kind == ReferenceKind::Link) {
            QCOMPARE(reference.path, QStringLiteral("parts/child.txt"));
            linkOrigin = true;
        }
    }
    QVERIFY(imageOrigin);
    QVERIFY(linkOrigin);
    extension->css += ".unused { background-image: url('parts/picture.png'); }";
    QVERIFY2(
        Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}),
        qPrintable(error.toString()));
    bool cssAsset = false;
    for (const auto &reference : candidate->references) {
        if (reference.kind == ReferenceKind::CssAsset) {
            QCOMPARE(reference.source.path, QStringLiteral("main.txt"));
            QCOMPARE(reference.path, QStringLiteral("parts/picture.png"));
            cssAsset = true;
        }
    }
    QVERIFY(cssAsset);
    const auto validCss = extension->css;
    const auto *withCss = candidate.get();
    extension->css += ".unused { background-image: url('missing.png'); }";
    QVERIFY(!Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}));
    QCOMPARE(candidate.get(), withCss);
    QCOMPARE(error.source.path, QStringLiteral("main.txt"));
    extension->css = validCss;
    const auto *previous = candidate.get();
    extension->html = "<img src='missing.png'>";
    QVERIFY(!Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}));
    QCOMPARE(candidate.get(), previous);
    QCOMPARE(error.source.path, QStringLiteral("parts/child.txt"));
    QVERIFY(error.message.contains("missing.png"));
    extension->html = "<img src='file:///tmp/host.png'>";
    QVERIFY(!Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}));
    QCOMPARE(candidate.get(), previous);
}

void MultiDocumentResourceTests::extensionFailurePreservesCandidate()
{
    const auto model = bundle({{"main.txt", ObjectType::Text, "\n@@demo"}});
    auto extension = std::make_shared<FixtureSourceExtension>();
    auto candidate = render(model);
    const auto *previous = candidate.get();
    extension->mode = SourceFixtureMode::RenderError;
    Diagnostic error;
    QVERIFY(!Composer::compose(model, candidate, error, {}, RenderProfile{{extension}}));
    QCOMPARE(candidate.get(), previous);
    QCOMPARE(error.source.path, QStringLiteral("main.txt"));
    QCOMPARE(error.source.line, 2);
    QCOMPARE(error.message, QStringLiteral("Custom render failure."));
    QCOMPARE(model.object(model.mainObjectId())->data, QByteArray("\n@@demo"));
}

void MultiDocumentResourceTests::neutralAndApplicationSyntax()
{
    const auto model = bundle({{"main.txt", ObjectType::Text, ">>\n1 + 2\n==arith\n3\n##"}});
    auto candidate = render(model);
    QVERIFY(candidate->document->toPlainText().contains("==arith"));
    QVERIFY(!candidate->html.contains("evaluation-input"));
    const ToyLispRenderer renderer;
    Diagnostic error;
    std::unique_ptr<RenderResult> result;
    QVERIFY(renderer.render({model, {}}, result, error));
    QVERIFY(!result->document()->toPlainText().contains("==arith"));
    QVERIFY(result->html().contains("class=\"evaluation-input\""));
    QVERIFY(result->document()->toPlainText().contains("1 + 2"));
}

MultiDocument MultiDocumentResourceTests::bundle(
    const QVector<ObjectInput> &files, const QString &main, const QString &style)
{
    MultiDocument seed;
    auto manifest = seed.manifest();
    manifest.objects.clear();
    manifest.mainObjectId.clear();
    manifest.styleSheetObjectId.clear();
    QHash<QString, QByteArray> data;
    for (const auto &file : files) {
        const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        manifest.objects.append({id, file.path, file.type});
        data.insert(file.path, file.data);
        if (file.path == main)
            manifest.mainObjectId = id;
        if (file.path == style)
            manifest.styleSheetObjectId = id;
    }
    MultiDocument model;
    QString error;
    if (!MultiDocument::fromManifest(manifest, data, model, error))
        qFatal("%s", qPrintable(error));
    return model;
}

QByteArray MultiDocumentResourceTests::png(const QColor &color)
{
    QImage image(48, 32, QImage::Format_ARGB32);
    image.fill(color);
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("Cannot encode PNG");
    return data;
}

std::unique_ptr<RenderCandidate> MultiDocumentResourceTests::render(const MultiDocument &model)
{
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    if (!Composer::compose(model, candidate, error))
        qFatal("%s", qPrintable(error.toString()));
    return candidate;
}

QVector<QTextImageFormat> MultiDocumentResourceTests::images(QTextDocument &document)
{
    QVector<QTextImageFormat> result;
    for (auto block = document.begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            if (it.fragment().charFormat().isImageFormat())
                result.append(it.fragment().charFormat().toImageFormat());
        }
    }
    return result;
}

QColor MultiDocumentResourceTests::imageColor(QTextDocument &document, const QUrl &url)
{
    const auto image = document.resource(QTextDocument::ImageResource, url).value<QImage>();
    if (image.isNull())
        qFatal("Missing image");
    return image.pixelColor(0, 0);
}

MultiDocument MultiDocumentResourceTests::snapshot(const MultiDocumentSession &session)
{
    MultiDocument model;
    QString error;
    if (!session.snapshot(model, error))
        qFatal("%s", qPrintable(error));
    return model;
}

void MultiDocumentResourceTests::nestedAndRepeatedIncludes()
{
    const auto model = bundle(
        {{"main.txt",
          ObjectType::Text,
          "Before\n<include href='chapters/one.txt'>\n<include href='chapters/one.txt'>\nAfter"},
         {"chapters/one.txt",
          ObjectType::Text,
          QString::fromUtf8("रामः\n\n<include href='../html/two.html'>").toUtf8()},
         {"html/two.html",
          ObjectType::Html,
          "<html><body><h2 id='anchor'>Nested</h2><p><img src='../images/p.png'>"
          "<a href='../links/target.txt#key'>target</a></p></body></html>"},
         {"images/p.png", ObjectType::Image, png(Qt::red)},
         {"links/target.txt", ObjectType::Text, "<include href=unquoted-broken-on-purpose>"}});
    auto candidate = render(model);
    QVERIFY(candidate->packageValidated);
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
    QCOMPARE(candidate->document->toPlainText().count("Nested"), 2);
    QCOMPARE(candidate->document->toPlainText().count(QString::fromUtf8("रामः")), 2);
    QVERIFY(candidate->document->toPlainText().contains("Before"));
    QVERIFY(candidate->document->toPlainText().endsWith("After"));
    const auto formats = images(*candidate->document);
    QCOMPARE(formats.size(), 2);
    for (const auto &image : formats) {
        const QUrl url(image.name());
        QCOMPARE(url.host(), model.id());
        QCOMPARE(url.path(), QStringLiteral("/images/p.png"));
        QCOMPARE(imageColor(*candidate->document, url), QColor(Qt::red));
    }
    const auto href = QUrl(candidate->document->find("target").charFormat().anchorHref());
    QCOMPARE(href.path(), QStringLiteral("/links/target.txt"));
    QCOMPARE(href.fragment(), QStringLiteral("key"));
    int includeCount = 0;
    bool includedOrigin = false;
    for (const auto &reference : candidate->references) {
        includeCount += reference.kind == ReferenceKind::Include;
        includedOrigin |= reference.kind == ReferenceKind::Image
                          && reference.source.path == "html/two.html";
    }
    QCOMPARE(includeCount, 4);
    QVERIFY(includedOrigin);
}

void MultiDocumentResourceTests::rendererAdapterLifetime()
{
    std::unique_ptr<RenderResult> result;
    QUrl imageUrl;
    {
        const auto model = bundle(
            {{"main.txt", ObjectType::Text, "<include href='child.html'>"},
             {"child.html",
              ObjectType::Html,
              "<h2 id='chapter'>Child</h2><p><img src='p.png'><a href='main.txt'>home</a></p>"},
             {"p.png", ObjectType::Image, png(Qt::magenta)}});
        ToyLispRenderer renderer;
        Diagnostic error;
        QVERIFY2(renderer.render({model, {}}, result, error), qPrintable(error.toString()));
        auto expected = render(model);
        QCOMPARE(result->html(), expected->html);
        QCOMPARE(result->document()->toPlainText(), expected->document->toPlainText());
        QCOMPARE(result->sourceMappings().size(), expected->mappings.size());
        QCOMPARE(result->references().size(), expected->references.size());
        imageUrl = QUrl(images(*result->document()).first().name());
        QVERIFY(result->isPackageValidated());
        const auto child = model.objectAtPath("child.html")->metadata.id;
        std::unique_ptr<RenderResult> content;
        QVERIFY(renderer.render({model, child}, content, error));
        QCOMPARE(content->document()->baseUrl().path(), QStringLiteral("/child.html"));
        auto *lastGood = result.get();
        QVERIFY(!renderer.render({model, model.objectAtPath("p.png")->metadata.id}, result, error));
        QCOMPARE(result.get(), lastGood);
        QVERIFY(!error.message.isEmpty());
    }
    // Neither snapshot, resolver, native comparison candidate nor renderer remain.
    QCOMPARE(imageColor(*result->document(), imageUrl), QColor(Qt::magenta));
    QVERIFY(result->document()->toPlainText().contains("Child"));
    QVERIFY(!result->references().isEmpty());
    QPointer<QTextDocument> document = result->document();
    result.reset();
    QVERIFY(document.isNull());
}

void MultiDocumentResourceTests::markdownAndLiteralReferences()
{
    const auto tick = QByteArray(3, char(0x60));
    auto model = bundle(
        {{"main.txt",
          ObjectType::Text,
          "<markdown>\n# Root\n<include href='chapters/md.txt'>\n</markdown>"},
         {"chapters/md.txt",
          ObjectType::Text,
          "<markdown>\n[link](../target.txt#anchor)\n\n![image](../images/p.png)\n\n"
          "[reference][id]\n\n[id]: ../target.txt#other\n\n"
              + tick
              + "\n[not a link](missing)\n![not an image](missing)\n<include href='missing'>\n"
              + tick + "\n</markdown>\n<lines>plain **literal**</lines>"},
         {"target.txt", ObjectType::Text, "<include>bad target that is not composed"},
         {"images/p.png", ObjectType::Image, png(Qt::green)}});
    auto candidate = render(model);
    QCOMPARE(
        QUrl(candidate->document->find("link").charFormat().anchorHref()).path(),
        QStringLiteral("/target.txt"));
    QVERIFY(candidate->document->toPlainText().contains("plain **literal**"));
    QVERIFY(candidate->document->toPlainText().contains("[not a link](missing)"));
    const auto formats = images(*candidate->document);
    QCOMPARE(formats.size(), 1);
    QCOMPARE(imageColor(*candidate->document, QUrl(formats.first().name())), QColor(Qt::green));
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
    for (const auto &reference : candidate->references)
        QVERIFY(reference.path != "missing");
}

void MultiDocumentResourceTests::cycles_data()
{
    QTest::addColumn<bool>("direct");
    QTest::newRow("self") << true;
    QTest::newRow("indirect") << false;
}

void MultiDocumentResourceTests::cycles()
{
    QFETCH(bool, direct);
    auto model = bundle(
        {{"main.txt", ObjectType::Text, "<include href='parts/a.txt'>"},
         {"parts/a.txt",
          ObjectType::Text,
          direct ? "<include href='a.txt'>" : "<include href='b.txt'>"},
         {"parts/b.txt", ObjectType::Text, "\n<include href='../main.txt'>"}});
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY(!Composer::compose(model, candidate, error));
    QVERIFY(!candidate);
    QVERIFY(error.message.contains("Cyclic include"));
    QVERIFY(error.message.contains("main.txt -> parts/a.txt"));
    QCOMPARE(
        error.source.path, direct ? QStringLiteral("parts/a.txt") : QStringLiteral("parts/b.txt"));
}

void MultiDocumentResourceTests::missingReferences_data()
{
    QTest::addColumn<QByteArray>("html");
    QTest::addColumn<QByteArray>("css");
    QTest::addColumn<QString>("origin");
    QTest::addColumn<int>("line");
    QTest::newRow("include") << QByteArray("\n<include href='missing.txt'>") << QByteArray()
                             << "main.txt" << 2;
    QTest::newRow("image") << QByteArray("\n<p><img src='missing.png'></p>") << QByteArray()
                           << "main.txt" << 2;
    QTest::newRow("link") << QByteArray("\n<a href='missing.txt#anchor'>link</a>") << QByteArray()
                          << "main.txt" << 2;
    QTest::newRow("linked-css") << QByteArray("\n<link rel='stylesheet' href='missing.css'>")
                                << QByteArray() << "main.txt" << 2;
    QTest::newRow("css-url") << QByteArray(
        "text") << QByteArray("p { color: red; }\np { background-image: url(missing.png); }")
                             << "styles/main.css" << 2;
    QTest::newRow("css-import") << QByteArray("text")
                                << QByteArray("/* comment */\n@import 'missing.css';")
                                << "styles/main.css" << 2;
    QTest::newRow("embedded-css") << QByteArray(
        "<style>\np { background: url(missing.png); }</style>")
                                  << QByteArray() << "main.txt" << 2;
    QTest::newRow("inline-css") << QByteArray("\n<p style=\"background: url(missing.png)\">x</p>")
                                << QByteArray() << "main.txt" << 2;
    QTest::newRow("markdown") << QByteArray("<markdown>\n![image](missing.png)\n</markdown>")
                              << QByteArray() << "main.txt" << 2;
    QTest::newRow("own-tag-css") << QByteArray(
        "<lines\n style=\"\nbackground-image: url(missing.png)\">\nverse\n</lines>")
                                 << QByteArray() << "main.txt" << 3;
}

void MultiDocumentResourceTests::missingReferences()
{
    QFETCH(QByteArray, html);
    QFETCH(QByteArray, css);
    QFETCH(QString, origin);
    QFETCH(int, line);
    auto candidate = render(bundle({{"main.txt", ObjectType::Text, "last good"}}));
    auto *previous = candidate.get();
    const auto model = bundle(
        {{"main.txt", ObjectType::Text, html}, {"styles/main.css", ObjectType::Css, css}},
        "main.txt",
        css.isNull() ? QString() : "styles/main.css");
    Diagnostic error;
    QVERIFY(!Composer::compose(model, candidate, error));
    QCOMPARE(candidate.get(), previous);
    QCOMPARE(candidate->document->toPlainText(), QStringLiteral("last good"));
    QCOMPARE(error.source.path, origin);
    QCOMPARE(error.source.line, line);
    QVERIFY2(error.message.contains("missing"), qPrintable(error.toString()));
}

void MultiDocumentResourceTests::pathErrors_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("above-root") << "../p.png";
    QTest::newRow("encoded-above-root") << "%2e%2e/p.png";
    QTest::newRow("absolute") << "/p.png";
    QTest::newRow("encoded-absolute") << "%2Fp.png";
    QTest::newRow("backslash") << "a%5cp.png";
    QTest::newRow("file") << "file:///tmp/p.png";
    QTest::newRow("network") << "https://example.invalid/p.png";
    QTest::newRow("authority") << "//example.invalid/p.png";
    QTest::newRow("foreign-package") << "multidocument://other/p.png";
    QTest::newRow("query") << "p.png?query";
    QTest::newRow("invalid-utf8") << "%ff.png";
    QTest::newRow("manifest") << "manifest.json";
}

void MultiDocumentResourceTests::pathErrors()
{
    QFETCH(QString, url);
    auto model = bundle(
        {{"main.txt", ObjectType::Text, ("<img src=\"" + url + "\">").toUtf8()},
         {"p.png", ObjectType::Image, png(Qt::red)}});
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY2(!Composer::compose(model, candidate, error), qPrintable(url));
    QVERIFY(!error.message.isEmpty());
    QVERIFY(!candidate);
}

void MultiDocumentResourceTests::encodedPaths_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<QString>("url");
    QTest::newRow("unicode-space") << "images/चित्र x.png" << "images/चित्र x.png";
    QTest::newRow("encoded-unicode")
        << "images/चित्र x.png"
        << "images/%E0%A4%9A%E0%A4%BF%E0%A4%A4%E0%A5%8D%E0%A4%B0%20x.png";
    QTest::newRow("hash-query") << "images/#?.png" << "images/%23%3F.png";
    QTest::newRow("percent") << "images/100%.png" << "images/100%25.png";
    QTest::newRow("decode-once") << "images/%2F.png" << "images/%252F.png";
    QTest::newRow("parent") << "images/p.png" << "sub/../images/p.png";
    QTest::newRow("ampersand") << "images/a&b.png" << "images/a&amp;b.png";
}

void MultiDocumentResourceTests::encodedPaths()
{
    QFETCH(QString, path);
    QFETCH(QString, url);
    auto model = bundle(
        {{"main.txt", ObjectType::Text, ("<img src=\"" + url + "\">").toUtf8()},
         {path, ObjectType::Image, png(Qt::blue)}});
    auto candidate = render(model);
    const auto format = images(*candidate->document).first();
    const QUrl target(format.name());
    QCOMPARE(target.path(QUrl::FullyDecoded), "/" + path);
    QCOMPARE(imageColor(*candidate->document, target), QColor(Qt::blue));
}

void MultiDocumentResourceTests::cssOriginsAndImports()
{
    const auto model = bundle(
        {{"main.txt",
          ObjectType::Text,
          "<link rel='stylesheet' href='styles/linked.css'>\n"
          "<style>p { background-image: url('images/root.png'); }</style>"
          "<p style=\"background-image: url('images/root.png')\">root</p>"
          "<include href='chapters/a.html'>"},
         {"chapters/a.html",
          ObjectType::Html,
          "<style>p { background-image: url('../images/root.png'); }</style><p>included</p>"},
         {"styles/linked.css",
          ObjectType::Css,
          "p { color: #008000; background-image: url('linked.png'); }"},
         {"styles/linked.png", ObjectType::Image, png(Qt::green)},
         {"assets/theme/main.css",
          ObjectType::Css,
          "@import 'nested/colors.css';\np { background-image: url('../images/p.png'); }\n"
          ".unused { property: u\\72 l('../images/p\\20 x.png'); content: 'url(missing)'; }\n"
          "/* url(missing) */"},
         {"assets/theme/nested/colors.css", ObjectType::Css, "p { color: #123456; }"},
         {"assets/images/p.png", ObjectType::Image, png(Qt::red)},
         {"assets/images/p x.png", ObjectType::Image, png(Qt::blue)},
         {"images/root.png", ObjectType::Image, png(Qt::yellow)}},
        "main.txt",
        "assets/theme/main.css");
    auto candidate = render(model);
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
    QCOMPARE(candidate->document->find("root").charFormat().foreground().color(), QColor("#008000"));
    // Qt gives embedded rules priority over imported sheets; no extra override is forced.
    bool selectedAsset = false;
    bool linkedAsset = false;
    bool imported = false;
    bool escaped = false;
    for (const auto &ref : candidate->references) {
        selectedAsset |= ref.path == "assets/images/p.png"
                         && ref.source.path == "assets/theme/main.css";
        linkedAsset |= ref.path == "styles/linked.png" && ref.source.path == "styles/linked.css";
        imported |= ref.path == "assets/theme/nested/colors.css";
        escaped |= ref.path == "assets/images/p x.png";
        QVERIFY(ref.path != "missing");
    }
    QVERIFY(selectedAsset);
    QVERIFY(linkedAsset);
    QVERIFY(imported);
    QVERIFY(escaped);
}

void MultiDocumentResourceTests::cssImportCycle()
{
    const auto model = bundle(
        {{"main.txt", ObjectType::Text, "text"},
         {"a.css", ObjectType::Css, "@import url('b.css'); p { color: #123456; }"},
         {"b.css", ObjectType::Css, "@import 'a.css'; p { font-weight: bold; }"}},
        "main.txt",
        "a.css");
    auto candidate = render(model);
    QVERIFY(candidate->packageValidated);
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
}

void MultiDocumentResourceTests::includeTypeAndSourceErrors_data()
{
    QTest::addColumn<int>("type");
    QTest::addColumn<QByteArray>("data");
    QTest::newRow("css") << int(ObjectType::Css) << QByteArray("p {}");
    QTest::newRow("audio") << int(ObjectType::Audio) << QByteArray("audio");
    QTest::newRow("binary") << int(ObjectType::Binary) << QByteArray("\0\xff", 2);
    QTest::newRow("invalid-text") << int(ObjectType::Text) << QByteArray("\xff", 1);
    QTest::newRow("syntax") << int(ObjectType::Text) << QByteArray("\n<lines>unclosed");
}

void MultiDocumentResourceTests::includeTypeAndSourceErrors()
{
    QFETCH(int, type);
    QFETCH(QByteArray, data);
    auto model = bundle(
        {{"main.txt", ObjectType::Text, "<include href='parts/child'>"},
         {"parts/child", ObjectType(type), data}});
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY(!Composer::compose(model, candidate, error));
    QVERIFY(!candidate);
    QCOMPARE(
        error.source.path,
        ObjectType(type) == ObjectType::Text ? QStringLiteral("parts/child")
                                             : QStringLiteral("main.txt"));
    if (data.contains("<lines>"))
        QCOMPARE(error.source.line, 2);
}

void MultiDocumentResourceTests::lifetimeAndIsolation()
{
    auto first = render(bundle(
        {{"main.txt", ObjectType::Text, "<img src='p.png'>"},
         {"p.png", ObjectType::Image, png(Qt::red)}}));
    auto second = render(bundle(
        {{"main.txt", ObjectType::Text, "<img src='p.png'>"},
         {"p.png", ObjectType::Image, png(Qt::blue)}}));
    const QUrl firstUrl(images(*first->document).first().name());
    const QUrl secondUrl(images(*second->document).first().name());
    QVERIFY(firstUrl.host() != secondUrl.host());
    auto document = std::move(first->document);
    first.reset();
    QCOMPARE(imageColor(*document, firstUrl), QColor(Qt::red));
    QCOMPARE(imageColor(*second->document, secondUrl), QColor(Qt::blue));
    const auto foreign = document->resource(QTextDocument::ImageResource, secondUrl).value<QImage>();
    QCOMPARE(foreign.size(), QSize(1, 1));
    QVERIFY(!document->unresolvedResources().isEmpty());
}

void MultiDocumentResourceTests::sessionEditsAndFileUndo()
{
    MultiDocumentSession session;
    const auto main = session.manifest().mainObjectId;
    QStringList ids;
    QString error;
    QVERIFY(session.importObjects({{"p.png", ObjectType::Image, png(Qt::red)}}, ids, error));
    auto *text = session.objectSession(main)->textDocument(error);
    QTextCursor cursor(text);
    cursor.insertText("<img src='p.png'>");
    cursor.setPosition(2);
    cursor.setPosition(7, QTextCursor::KeepAnchor);
    const auto revision = session.revision();
    const auto undo = text->availableUndoSteps();
    auto candidate = render(snapshot(session));
    QCOMPARE(session.revision(), revision);
    QCOMPARE(text->availableUndoSteps(), undo);
    QCOMPARE(cursor.anchor(), 2);
    QCOMPARE(cursor.position(), 7);
    QVERIFY(session.isModified());
    QVERIFY(session.renameObject(ids.first(), "renamed.png", error));
    const auto originalText = text->toPlainText();
    auto *previous = candidate.get();
    Diagnostic diagnostic;
    QVERIFY(!Composer::compose(snapshot(session), candidate, diagnostic));
    QCOMPARE(candidate.get(), previous);
    QCOMPARE(text->toPlainText(), originalText);
    QVERIFY(session.undoFileAction(error));
    QVERIFY(Composer::compose(snapshot(session), candidate, diagnostic));
    QVERIFY(session.removeObject(ids.first(), error));
    QVERIFY(!Composer::compose(snapshot(session), candidate, diagnostic));
    QVERIFY(session.undoFileAction(error));
    QVERIFY(Composer::compose(snapshot(session), candidate, diagnostic));
}

void MultiDocumentResourceTests::imageReplaceAndUndo()
{
    MultiDocumentSession session;
    QString error;
    QStringList ids;
    QVERIFY(session.importObjects({{"p.png", ObjectType::Image, png(Qt::red)}}, ids, error));
    QTextCursor cursor(session.objectSession(session.manifest().mainObjectId)->textDocument(error));
    cursor.insertText("<img src='p.png'>");
    auto first = render(snapshot(session));
    const QUrl url(images(*first->document).first().name());
    QVERIFY(session.replaceObject(ids.first(), ObjectType::Image, png(Qt::blue), error));
    auto second = render(snapshot(session));
    QCOMPARE(imageColor(*first->document, url), QColor(Qt::red));
    QCOMPARE(imageColor(*second->document, url), QColor(Qt::blue));
    QVERIFY(session.undoFileAction(error));
    auto restored = render(snapshot(session));
    QCOMPARE(imageColor(*restored->document, url), QColor(Qt::red));
    QVERIFY(session.replaceObject(ids.first(), ObjectType::Image, "not an image", error));
    Diagnostic diagnostic;
    QVERIFY(!Composer::compose(snapshot(session), restored, diagnostic));
}

void MultiDocumentResourceTests::blockedHostResources()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("host.png");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const auto bytes = png(Qt::red);
    QCOMPARE(file.write(bytes), qint64(bytes.size()));
    file.close();
    const auto model = bundle(
        {{"main.txt", ObjectType::Text, ("<img src='" + path + "'>").toUtf8()}});
    std::unique_ptr<RenderCandidate> candidate;
    Diagnostic error;
    QVERIFY(!Composer::compose(model, candidate, error));
    QVERIFY(!candidate);
}

void MultiDocumentResourceTests::actualLayoutAndScreenshot()
{
    const auto model = bundle(
        {{"main.txt",
          ObjectType::Text,
          "<h1>MultiDocument — M08</h1><include href='chapters/one.txt'>"},
         {"chapters/one.txt",
          ObjectType::Text,
          QString::fromUtf8(
              "वसुधैव कुटुम्बकम्।\n\n"
              "<img src='../images/p.png'>\n\n<markdown>\n"
              "**Paketinternes Bild** und [Link](../target.txt#anchor).\n</markdown>")
              .toUtf8()},
         {"images/p.png", ObjectType::Image, png(QColor("#315d7a"))},
         {"target.txt", ObjectType::Text, "Target"},
         {"styles/theme.css",
          ObjectType::Css,
          "h1 { color: #315d7a; } .devanagari { color: #8b431b; font-size: 20pt; }"}},
        "main.txt",
        "styles/theme.css");
    auto candidate = render(model);
    QImage image(700, 380, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.translate(16, 16);
    candidate->document->setTextWidth(668);
    candidate->document->drawContents(&painter);
    painter.end();
    QVERIFY(image.save("toylisp-multidocument-resources.png"));
    QVERIFY(candidate->document->unresolvedResources().isEmpty());
}

void MultiDocumentResourceTests::svgResources_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::addColumn<bool>("valid");
    QTest::newRow("shape") << QByteArray("<rect width='16' height='16' fill='red'/>") << true;
    QTest::newRow("embedded-png")
        << QByteArray("<image width='16' height='16' xlink:href='data:image/png;base64,")
               + png(Qt::red).toBase64() + "'/>"
        << true;
    QTest::newRow("linked-image") << QByteArray(
        "<image width='16' height='16' xlink:href='/tmp/host-image.png'/>")
                                  << false;
    QTest::newRow("fragment-image")
        << QByteArray("<image width='16' height='16' xlink:href='#host-image.png'/>") << false;
    QTest::newRow("nested-svg-data")
        << QByteArray("<image width='16' height='16' xlink:href='data:image/svg+xml;base64,")
               + QByteArray("<svg/>").toBase64() + "'/>"
        << false;
}

void MultiDocumentResourceTests::svgResources()
{
    if (!QImageReader::supportedImageFormats().contains("svg"))
        QSKIP("The optional Qt SVG image plugin is unavailable");
    QFETCH(QByteArray, content);
    QFETCH(bool, valid);
    const auto data = QByteArray(
                          "<svg xmlns='http://www.w3.org/2000/svg' "
                          "xmlns:xlink='http://www.w3.org/1999/xlink' width='16' height='16'>")
                      + content + "</svg>";
    auto model = bundle(
        {{"main.txt", ObjectType::Text, "<img src='p.svg'>"}, {"p.svg", ObjectType::Image, data}});
    Diagnostic error;
    std::unique_ptr<RenderCandidate> candidate;
    QCOMPARE(Composer::compose(model, candidate, error), valid);
    if (valid)
        QCOMPARE(
            imageColor(*candidate->document, QUrl(images(*candidate->document).first().name())),
            QColor(Qt::red));
    else {
        QVERIFY(!candidate);
        QVERIFY(error.message.contains("SVG"));
    }
    const auto linked = QByteArray("<?xml-stylesheet type=\"text/css\" href=\"/tmp/host.css\"?>")
                        + data;
    model = bundle(
        {{"main.txt", ObjectType::Text, "<img src='p.svg'>"}, {"p.svg", ObjectType::Image, linked}});
    QVERIFY(!Composer::compose(model, candidate, error));
    QVERIFY(error.message.contains("linked stylesheets"));
}

void MultiDocumentResourceTests::includeDepthAndNonrecursiveLinks()
{
    QVector<ObjectInput> files;
    for (int i = 0; i < 65; ++i)
        files.append(
            {QString::number(i) + ".txt",
             ObjectType::Text,
             i == 64 ? QByteArray("end")
                     : ("<include href='" + QString::number(i + 1) + ".txt'>").toUtf8()});
    auto model = bundle(files, "0.txt");
    Diagnostic error;
    std::unique_ptr<RenderCandidate> candidate;
    QVERIFY(!Composer::compose(model, candidate, error));
    QVERIFY(error.message.contains("64"));
    files[63].data = "end";
    model = bundle(files, "0.txt");
    QVERIFY(Composer::compose(model, candidate, error));
    QVERIFY(candidate->document->toPlainText().contains("end"));
    model = bundle(
        {{"main.txt",
          ObjectType::Text,
          "<a href='other.txt'>other</a> <a href='#local'>local</a> "
          "<a href='https://example.invalid/path?q=x#anchor'>web</a>"},
         {"other.txt", ObjectType::Text, "<a href='main.txt'>back</a><include href='missing'>"}});
    candidate = render(model);
    QCOMPARE(
        QUrl(candidate->document->find("local").charFormat().anchorHref()).path(),
        QStringLiteral("/main.txt"));
    QCOMPARE(
        candidate->document->find("web").charFormat().anchorHref(),
        QStringLiteral("https://example.invalid/path?q=x#anchor"));
}

void MultiDocumentResourceTests::includedReferenceError()
{
    const auto model = bundle(
        {{"main.txt", ObjectType::Text, "<include href='parts/child.txt'>"},
         {"parts/child.txt", ObjectType::Text, "paragraph\n\n<img src='../missing.png'>"}});
    Diagnostic error;
    std::unique_ptr<RenderCandidate> candidate;
    QVERIFY(!Composer::compose(model, candidate, error));
    QCOMPARE(error.source.path, QStringLiteral("parts/child.txt"));
    QCOMPARE(error.source.line, 3);
}

QTEST_MAIN(MultiDocumentResourceTests)
