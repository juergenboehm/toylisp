#include "rendercontracttests.h"
#include "cmake/consumer/testsourceextension.h"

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

QTEST_MAIN(RenderContractTests)
