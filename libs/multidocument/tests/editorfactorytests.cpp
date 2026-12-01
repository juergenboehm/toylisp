#include "editorfactorytests.h"
#include "multidocument/multidocumentsession.h"
#include <QTextCursor>

using namespace multidocument;

ProbeEditorAdapter::ProbeEditorAdapter(
    QPlainTextEdit &editor,
    const std::shared_ptr<ObjectSession> &content,
    std::shared_ptr<EditorFactoryProbe> probe)
    : SourceEditorAdapter(editor, content)
    , probe(std::move(probe))
{}

void ProbeEditorAdapter::cancelPendingWork()
{
    ++probe->cancellations;
}

std::unique_ptr<SourceEditorAdapter> ProbeEditorFactory::build(
    const SourceEditorRequest &request, QString &error) const
{
    ++probe->builds;
    if (mode == EditorFixtureMode::Empty)
        return {};
    auto *widget = new QPlainTextEdit(
        mode == EditorFixtureMode::WrongParent ? nullptr : request.parent);
    probe->widget = widget;
    if (mode != EditorFixtureMode::WrongDocument)
        widget->setDocument(&request.document);
    const auto content = mode == EditorFixtureMode::WrongContent
                             ? std::make_shared<ObjectSession>(ObjectType::Text, QByteArray())
                             : request.content;
    auto adapter = std::make_unique<ProbeEditorAdapter>(*widget, content, probe);
    if (mode == EditorFixtureMode::Error)
        error = "Fixture factory failed.";
    if (mode == EditorFixtureMode::Parented)
        adapter->setParent(request.parent);
    return adapter;
}

void EditorFactoryTests::sharedDocument_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("text") << int(ObjectType::Text);
    QTest::newRow("html") << int(ObjectType::Html);
    QTest::newRow("css") << int(ObjectType::Css);
}

void EditorFactoryTests::sharedDocument()
{
    QFETCH(int, type);
    MultiDocumentSession session;
    QString error;
    QStringList ids;
    QVERIFY(
        session
            .importObjects({{"source", ObjectType(type), "<h1>literal</h1>\r\nnext"}}, ids, error));
    const auto content = session.objectSession(ids.first());
    auto *document = content->textDocument(error);
    QTextCursor(document).insertText("prior edit ");
    const auto steps = document->availableUndoSteps();
    const auto revision = session.revision();
    const auto bytes = content->data();
    const ObjectMetadata metadata{ids.first(), "source", ObjectType(type)};
    QWidget parent;
    const PlainTextEditorFactory factory;
    auto adapter = factory.create(content, metadata, &parent, error);
    QVERIFY2(adapter, qPrintable(error));
    QCOMPARE(adapter->editor()->document(), document);
    QCOMPARE(adapter->editor()->toPlainText(), QStringLiteral("prior edit <h1>literal</h1>\nnext"));
    QCOMPARE(document->availableUndoSteps(), steps);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(content->data(), bytes);
    adapter->editor()->undo();
    QCOMPARE(document->toPlainText(), QStringLiteral("<h1>literal</h1>\nnext"));
    adapter->editor()->redo();
    QCOMPARE(content->data(), bytes);
    adapter->setTextPointSize(19.25);
    QCOMPARE(adapter->editor()->font().pointSizeF(), 19.25);
    adapter->resetTextSize();
    QVERIFY(adapter->editor()->font().pointSizeF() != 19.25);
    QPointer<QPlainTextEdit> widget = adapter->editor();
    adapter.reset();
    QVERIFY(widget.isNull());
    QCOMPARE(content->textDocument(error), document);
    QCOMPARE(document->availableUndoSteps(), steps);
}

void EditorFactoryTests::invalidFactory_data()
{
    QTest::addColumn<int>("mode");
    QTest::newRow("empty") << int(EditorFixtureMode::Empty);
    QTest::newRow("error-with-editor") << int(EditorFixtureMode::Error);
    QTest::newRow("wrong-document") << int(EditorFixtureMode::WrongDocument);
    QTest::newRow("wrong-content") << int(EditorFixtureMode::WrongContent);
    QTest::newRow("wrong-parent") << int(EditorFixtureMode::WrongParent);
    QTest::newRow("parented-adapter") << int(EditorFixtureMode::Parented);
}

void EditorFactoryTests::invalidFactory()
{
    QFETCH(int, mode);
    MultiDocumentSession session;
    const auto metadata = session.manifest().objects.first();
    const auto content = session.objectSession(metadata.id);
    QString error;
    auto *document = content->textDocument(error);
    QTextCursor(document).insertText("keep existing undo");
    const auto revision = session.revision();
    const auto steps = document->availableUndoSteps();
    ProbeEditorFactory factory;
    factory.mode = EditorFixtureMode(mode);
    QWidget parent;
    auto result = factory.create(content, metadata, &parent, error);
    QVERIFY(!result);
    QVERIFY(!error.isEmpty());
    QVERIFY(factory.probe->widget.isNull());
    QCOMPARE(factory.probe->builds, 1);
    QCOMPARE(factory.probe->cancellations, mode == int(EditorFixtureMode::Empty) ? 0 : 1);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(document->availableUndoSteps(), steps);
    QCOMPARE(document->toPlainText(), QStringLiteral("keep existing undo"));
}

void EditorFactoryTests::invalidInputs()
{
    MultiDocumentSession session;
    const auto metadata = session.manifest().objects.first();
    const auto content = session.objectSession(metadata.id);
    ProbeEditorFactory factory;
    QString error;
    QVERIFY(!factory.create({}, metadata, nullptr, error));
    auto binary = metadata;
    binary.type = ObjectType::Binary;
    QVERIFY(!factory.create(content, binary, nullptr, error));
    QVERIFY(session.removeObject(metadata.id, error));
    QVERIFY(!factory.create(content, metadata, nullptr, error));
    QVERIFY(error.contains("active text"));
    QStringList ids;
    QVERIFY(
        session.importObjects({{"broken.txt", ObjectType::Text, QByteArray("\xff", 1)}}, ids, error));
    const auto broken = session.objectSession(ids.first());
    QVERIFY(!factory.create(broken, {ids.first(), "broken.txt", ObjectType::Text}, nullptr, error));
    QCOMPARE(broken->data(), QByteArray("\xff", 1));
    QCOMPARE(factory.probe->builds, 0);
}

void EditorFactoryTests::invalidationAndUndo()
{
    MultiDocumentSession session;
    const auto metadata = session.manifest().objects.first();
    const auto original = session.objectSession(metadata.id);
    const auto generation = original->generation();
    ProbeEditorFactory factory;
    QString error;
    auto adapter = factory.create(original, metadata, nullptr, error);
    QVERIFY(adapter);
    QVERIFY(!adapter->editor()->isReadOnly());
    QVERIFY(session.replaceObject(metadata.id, ObjectType::Text, "replacement", error));
    QCOMPARE(factory.probe->cancellations, 1);
    QVERIFY(adapter->editor()->isReadOnly());
    QVERIFY(!original->acceptsResult(generation));
    adapter->activate();
    QVERIFY(adapter->editor()->isReadOnly());
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.objectSession(metadata.id), original);
    adapter->activate();
    QVERIFY(!adapter->editor()->isReadOnly());
    QVERIFY(!original->acceptsResult(generation));
    QCOMPARE(factory.probe->cancellations, 1);
}

void EditorFactoryTests::widgetOwnership()
{
    MultiDocumentSession session;
    const auto metadata = session.manifest().objects.first();
    const auto content = session.objectSession(metadata.id);
    const PlainTextEditorFactory factory;
    QString error;
    auto parent = std::make_unique<QWidget>();
    auto adapter = factory.create(content, metadata, parent.get(), error);
    QVERIFY(adapter);
    parent.reset();
    QVERIFY(!adapter->editor());
    adapter->activate();
    adapter->cancelPendingWork();
    adapter->setTextPointSize(20);
    adapter.reset();
    QVERIFY(content->textDocument(error));
}

QTEST_MAIN(EditorFactoryTests)
