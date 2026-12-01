#include "rendercontracttests.h"
#include "cmake/consumer/testsourceextension.h"
#include "multidocument/htmlrenderer.h"
#include "multidocument/imagedecoder.h"
#include <QBuffer>
#include <QTextTable>

#include "cmake/consumer/testrenderer.h"
#include <QPointer>

using namespace multidocument;
using namespace multidocument::render;

void RenderContractTests::successAndOwnership()
{
    std::unique_ptr<RenderResult> result;
    Diagnostic error{{"old.txt"}, "old error"};
    QString mainId;
    {
        MultiDocument snapshot;
        mainId = snapshot.mainObjectId();
        auto renderer = std::make_unique<FixtureRenderer>();
        QByteArray before;
        QVERIFY(snapshot.manifest().toJson(before, error.message));
        QVERIFY(renderer->render({snapshot, {}}, result, error));
        QVERIFY(error.message.isEmpty());
        QCOMPARE(renderer->requestedObjects.last(), QString());
        QCOMPARE(result->document()->toPlainText().trimmed(), QStringLiteral("Alternative:"));
        QCOMPARE(result->sourceMappings().first().source.path, QStringLiteral("main.txt"));
        QCOMPARE(result->references().first().url, QUrl("https://example.invalid/"));
        QVERIFY(result->isPackageValidated());
        QVERIFY(!result->document()->parent());
        QByteArray after;
        QVERIFY(snapshot.manifest().toJson(after, error.message));
        QCOMPARE(after, before);
        QVERIFY(renderer->render({snapshot, mainId}, result, error));
        QCOMPARE(renderer->requestedObjects.last(), mainId);
    }
    // Both renderer and snapshot are gone; the consumer still owns the result.
    QPointer<QTextDocument> document = result->document();
    QVERIFY(document);
    QVERIFY(!result->html().isEmpty());
    QVERIFY(!result->references().isEmpty());
    result.reset();
    QVERIFY(document.isNull());
}

void RenderContractTests::failuresPreserveOutput_data()
{
    QTest::addColumn<int>("mode");
    for (const auto mode :
         {RenderFixtureMode::Error,
          RenderFixtureMode::Empty,
          RenderFixtureMode::MissingDocument,
          RenderFixtureMode::Unvalidated,
          RenderFixtureMode::Parented,
          RenderFixtureMode::ErrorResult})
        QTest::newRow(qPrintable(QString::number(int(mode)))) << int(mode);
}

void RenderContractTests::failuresPreserveOutput()
{
    QFETCH(int, mode);
    const MultiDocument snapshot;
    FixtureRenderer renderer;
    std::unique_ptr<RenderResult> result;
    Diagnostic error;
    QVERIFY(renderer.render({snapshot, {}}, result, error));
    auto *lastGood = result.get();
    QPointer<QTextDocument> document = result->document();
    renderer.mode = RenderFixtureMode(mode);
    QVERIFY(!renderer.render({snapshot, {}}, result, error));
    QCOMPARE(result.get(), lastGood);
    QCOMPARE(result->document(), document.data());
    QVERIFY(!error.message.isEmpty());
    QCOMPARE(error.source.path, QStringLiteral("main.txt"));
    if (renderer.mode == RenderFixtureMode::Error
        || renderer.mode == RenderFixtureMode::ErrorResult) {
        QCOMPARE(error.source.line, 3);
        QCOMPARE(error.source.column, 4);
        QCOMPARE(error.toString(), QStringLiteral("main.txt:3:4: Fixture renderer failed."));
    }
    result.reset();
    QVERIFY(document.isNull());
}

void RenderContractTests::explicitProfile()
{
    const RenderProfile neutral;
    QVERIFY(neutral.sourceExtensions.isEmpty());
    QVERIFY(!neutral.paragraphClassifier);
    QVERIFY(neutral.baseStyleSheet.isEmpty());
    RenderProfile copy;
    std::weak_ptr<const ParagraphClassifier> lifetime;
    {
        RenderProfile profile;
        profile.sourceExtensions = {std::make_shared<FixtureSourceExtension>()};
        profile.paragraphClassifier = std::make_shared<FixtureParagraphClassifier>();
        profile.baseStyleSheet = ".fixture { color: red; }";
        lifetime = profile.paragraphClassifier;
        copy = profile;
    }
    QVERIFY(!lifetime.expired());
    QCOMPARE(copy.paragraphClassifier->classes("consumer"), QStringList{"fixture"});
    QCOMPARE(copy.sourceExtensions.size(), 1);
    copy = {};
    QVERIFY(lifetime.expired());
}

void RenderContractTests::htmlPipelineAndLifetime()
{
    std::unique_ptr<RenderResult> result;
    QUrl imageUrl;
    {
        auto initial = MultiDocument::plainTextTemplate();
        initial.objects[0].data = "Intro\n\n<include href='parts/one.txt'><img src='picture.png'>";
        initial.objects.append(
            {"parts/one.txt", ObjectType::Text, "<markdown>**included**</markdown>"});
        QImage image(4, 3, QImage::Format_RGB32);
        image.fill(Qt::green);
        QByteArray bytes;
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::WriteOnly);
        QVERIFY(image.save(&buffer, "PNG"));
        initial.objects.append({"picture.png", ObjectType::Image, bytes});
        MultiDocument model;
        QString error;
        QVERIFY(MultiDocument::create(initial, model, error));
        RenderProfile profile;
        profile.defaultFont = QFont("serif", 17);
        const HtmlRenderer renderer(profile);
        Diagnostic diagnostic;
        QVERIFY2(renderer.render({model, {}}, result, diagnostic), qPrintable(diagnostic.toString()));
        QVERIFY(result->isPackageValidated());
        QVERIFY(result->document()->toPlainText().contains("included"));
        QVERIFY(result->document()->find("included").charFormat().fontWeight() >= QFont::Bold);
        QCOMPARE(result->document()->defaultFont().pointSizeF(), 17.0);
        bool child = false;
        for (const auto &mapping : result->sourceMappings())
            child |= mapping.source.path == "parts/one.txt";
        QVERIFY(child);
        for (const auto &reference : result->references()) {
            if (reference.kind == ReferenceKind::Image)
                imageUrl = reference.url;
        }
        QVERIFY(!imageUrl.isEmpty());
    }
    const auto image
        = result->document()->resource(QTextDocument::ImageResource, imageUrl).value<QImage>();
    QVERIFY(!image.isNull());
    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::green));
}

void RenderContractTests::htmlErrorsPreserveResult()
{
    const HtmlRenderer renderer;
    std::unique_ptr<RenderResult> result;
    Diagnostic error;
    QVERIFY(renderer.render({MultiDocument(), {}}, result, error));
    const auto *previous = result.get();
    for (const auto &text :
         {"<include href='missing.txt'>",
          "<img src='file:///tmp/host.png'>",
          "<include href='main.txt'>"}) {
        auto initial = MultiDocument::plainTextTemplate();
        initial.objects[0].data = text;
        MultiDocument model;
        QString message;
        QVERIFY(MultiDocument::create(initial, model, message));
        QVERIFY(!renderer.render({model, {}}, result, error));
        QCOMPARE(result.get(), previous);
        QVERIFY(!error.message.isEmpty());
        QCOMPARE(error.source.path, QStringLiteral("main.txt"));
    }
}

void RenderContractTests::publicImageDecoder()
{
    DecodedImage decoded;
    Diagnostic error;
    QVERIFY(
        ImageDecoder::decode(
            "<svg xmlns='http://www.w3.org/2000/svg' width='4' height='3'><rect width='4' "
            "height='3' fill='red'/></svg>",
            {"image.svg"},
            decoded,
            error));
    QCOMPARE(decoded.image.size(), QSize(4, 3));
    const auto image = decoded.image;
    QVERIFY(!ImageDecoder::decode(
        "<svg xmlns='http://www.w3.org/2000/svg'><image href='file:///tmp/host.png'/></svg>",
        {"bad.svg"},
        decoded,
        error));
    QCOMPARE(decoded.image, image);
    QVERIFY(!error.message.isEmpty());
}

QTEST_MAIN(RenderContractTests)
