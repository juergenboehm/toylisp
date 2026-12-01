#include "multidocumentsessiontests.h"

#include "multidocument/documentlimits.h"
#include <QDataStream>
#include <QFile>
#include <QFont>
#include <QPointer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTextCursor>

using namespace multidocument;

CommitFailureOutput::CommitFailureOutput(const QString &path)
    : output(createAtomicOutput(path))
{}

bool CommitFailureOutput::open(QString &error)
{
    return output->open(error);
}

QIODevice &CommitFailureOutput::device()
{
    return output->device();
}

bool CommitFailureOutput::commit(QString &error)
{
    error = QStringLiteral("Injected commit failure");
    return false;
}

void CommitFailureOutput::cancel()
{
    output->cancel();
}

QByteArray MultiDocumentSessionTests::snapshot(const MultiDocumentSession &session)
{
    MultiDocument model;
    QString error;
    if (!session.snapshot(model, error))
        qFatal("Invalid session snapshot: %s", qPrintable(error));
    QByteArray json;
    if (!model.manifest().toJson(json, error))
        qFatal("Invalid manifest");
    QByteArray result;
    QDataStream stream(&result, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : model.objects()) {
        stream << quint32(object.data.size());
        stream.writeRawData(object.data.constData(), object.data.size());
    }
    return result;
}

QTextDocument *MultiDocumentSessionTests::text(MultiDocumentSession &session, const QString &id)
{
    QString error;
    auto content = session.objectSession(id);
    auto *document = content ? content->textDocument(error) : nullptr;
    if (!document)
        qFatal("Missing text document: %s", qPrintable(error));
    return document;
}

void MultiDocumentSessionTests::append(QTextDocument *document, const QString &value)
{
    QTextCursor cursor(document);
    cursor.movePosition(QTextCursor::End);
    cursor.beginEditBlock();
    cursor.insertText(value);
    cursor.endEditBlock();
}

QByteArray MultiDocumentSessionTests::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Could not read fixture");
    return file.readAll();
}

bool MultiDocumentSessionTests::writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

ArchiveStore MultiDocumentSessionTests::failingStore()
{
    return ArchiveStore(
        [](const QString &path) { return std::make_unique<CommitFailureOutput>(path); });
}

void MultiDocumentSessionTests::templateSession()
{
    auto initial = MultiDocument::plainTextTemplate();
    initial.objects[0].data = "Existing seed text";
    initial.objects[1].data = "p { color: purple; }";
    MultiDocument document;
    QString error;
    QVERIFY(MultiDocument::create(initial, document, error));
    MultiDocumentSession session(document);
    QCOMPARE(session.manifest().documentId, document.id());
    QCOMPARE(session.manifest().mainObjectId, document.mainObjectId());
    QVERIFY(session.filePath().isEmpty());
    QVERIFY(session.isModified());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.canRedoFileAction());
    auto *source = text(session, document.mainObjectId());
    QCOMPARE(source->toPlainText(), QStringLiteral("Existing seed text"));
    QVERIFY(!source->isUndoAvailable());
    const auto revision = session.revision();
    QTextCursor(source).insertText("Edit ");
    source->undo();
    QCOMPARE(source->toPlainText(), QStringLiteral("Existing seed text"));
    QVERIFY(session.revision() > revision);
    QVERIFY(session.isModified());
    QTemporaryDir directory;
    QVERIFY(session.save(directory.filePath("seed.zip"), ArchiveStore(), error));
    QVERIFY(!session.isModified());
    MultiDocument loaded;
    QVERIFY(ArchiveStore().load(session.filePath(), loaded, error));
    QCOMPARE(loaded.id(), document.id());
    QCOMPARE(loaded.object(loaded.mainObjectId())->data, initial.objects[0].data);
    QCOMPARE(loaded.object(loaded.styleSheetObjectId())->data, initial.objects[1].data);
}

void MultiDocumentSessionTests::initialAndNoops()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    QString error;
    QVERIFY(session.isModified());
    QVERIFY(session.filePath().isEmpty());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.canRedoFileAction());
    QVERIFY(session.undoFileActionText().isEmpty());
    QVERIFY(session.redoFileActionText().isEmpty());
    QVERIFY(!session.undoFileAction(error));
    QVERIFY(!session.redoFileAction(error));
    const auto main = session.manifest().mainObjectId;
    const auto before = snapshot(session);
    const auto revision = session.revision();
    QVERIFY(text(session, main));
    QCOMPARE(snapshot(session), before);
    QCOMPARE(session.revision(), revision);
    QVERIFY(session.save(directory.filePath("initial.zip"), ArchiveStore(), error));
    QVERIFY(!session.isModified());
    QVERIFY(!session.isObjectModified(main));
    QVERIFY(!session.isObjectModified("missing"));
    QVERIFY(session.renameObject(main, "main.txt", error));
    QVERIFY(session.replaceObject(main, ObjectType::Text, {}, error));
    QVERIFY(session.setMainObjectId(main, error));
    QVERIFY(session.setStyleSheetObjectId(session.manifest().styleSheetObjectId, error));
    QStringList ids{"unchanged"};
    QVERIFY(session.importObjects({}, ids, error));
    QVERIFY(ids.isEmpty());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.isModified());
    QCOMPARE(session.revision(), revision);
}

void MultiDocumentSessionTests::createUndoRedo_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("text") << int(ObjectType::Text);
    QTest::newRow("html-source") << int(ObjectType::Html);
    QTest::newRow("css-source") << int(ObjectType::Css);
}

void MultiDocumentSessionTests::createUndoRedo()
{
    QFETCH(int, type);
    MultiDocumentSession session;
    QString error;
    QString id;
    QVERIFY(session.createObject("folder/new.txt", ObjectType(type), id, error));
    auto content = session.objectSession(id);
    auto *document = text(session, id);
    const auto token = content->generation();
    append(document, "<h1>draft</h1>\n");
    QCOMPARE(document->toPlainText(), QStringLiteral("<h1>draft</h1>\n"));
    QVERIFY(session.undoFileActionText().contains("folder/new.txt"));
    QVERIFY(session.undoFileAction(error));
    QVERIFY(!session.objectSession(id));
    QVERIFY(!content->isActive());
    QVERIFY(!content->acceptsResult(token));
    QVERIFY(session.canRedoFileAction());
    QVERIFY(session.redoFileAction(error));
    QCOMPARE(session.objectSession(id).get(), content.get());
    QCOMPARE(text(session, id), document);
    QCOMPARE(content->data(), QByteArray("<h1>draft</h1>\n"));
    QVERIFY(content->isActive());
    QVERIFY(!content->acceptsResult(token));
    document->undo();
    QVERIFY(content->data().isEmpty());
    document->redo();
    QCOMPARE(content->data(), QByteArray("<h1>draft</h1>\n"));
}

void MultiDocumentSessionTests::batchImport()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto source = directory.filePath("source.txt");
    const auto binary = directory.filePath("audio.bin");
    QVERIFY(writeFile(source, QByteArray("source\r\n")));
    QVERIFY(writeFile(binary, QByteArray("\0\xff\1", 3)));
    MultiDocumentSession session;
    const auto initial = snapshot(session);
    QStringList ids;
    QString error;
    QVERIFY2(
        session.importFiles(
            {{source, "chapters/imported.txt", ObjectType::Text},
             {binary, "audio/sound.bin", ObjectType::Audio}},
            ids,
            error),
        qPrintable(error));
    QCOMPARE(ids.size(), 2);
    auto imported = session.objectSession(ids[0]);
    auto audio = session.objectSession(ids[1]);
    auto *document = text(session, ids[0]);
    append(document, "edited\n");
    QVERIFY(writeFile(source, "changed externally"));
    QCOMPARE(imported->data(), QByteArray("source\r\nedited\r\n"));
    QCOMPARE(audio->data(), QByteArray("\0\xff\1", 3));
    QVERIFY(!audio->textDocument(error));
    QVERIFY(!error.isEmpty());
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(snapshot(session), initial);
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(session.redoFileAction(error));
    QCOMPARE(session.objectSession(ids[0]).get(), imported.get());
    QCOMPARE(session.objectSession(ids[1]).get(), audio.get());
    QCOMPARE(imported->data(), QByteArray("source\r\nedited\r\n"));
    QVERIFY(document->isUndoAvailable());

    const auto before = snapshot(session);
    QStringList unchanged{"sentinel"};
    QVERIFY(!session.importFiles(
        {{source, "would-be-added.txt", ObjectType::Text},
         {directory.filePath("missing"), "missing.txt", ObjectType::Text}},
        unchanged,
        error));
    QCOMPARE(unchanged, QStringList{"sentinel"});
    QCOMPARE(snapshot(session), before);
}

void MultiDocumentSessionTests::importConflicts_data()
{
    QTest::addColumn<QString>("choice");
    for (const auto &choice : QStringList{
             "rename",
             "replace",
             "cancel",
             "cancel-after-replace",
             "no-resolver",
             "loop",
             "invalid-name"})
        QTest::newRow(qPrintable(choice)) << choice;
}

void MultiDocumentSessionTests::importConflicts()
{
    QFETCH(QString, choice);
    MultiDocumentSession session;
    const auto main = session.manifest().mainObjectId;
    auto original = session.objectSession(main);
    auto *document = text(session, main);
    append(document, "unsaved");
    const auto before = snapshot(session);
    const auto revision = session.revision();
    QSignalSpy invalidated(original.get(), &ObjectSession::invalidated);
    int decisions = 0;
    bool correctContext = true;
    ConflictResolver resolver;
    if (choice != "no-resolver") {
        resolver = [&](const ObjectInput &input, const ObjectMetadata &existing) {
            ++decisions;
            correctContext &= input.path == QStringLiteral("main.txt") && existing.id == main;
            if (choice == "cancel-after-replace")
                return ConflictResolution{
                    decisions == 1 ? ConflictAction::Replace : ConflictAction::Cancel, {}};
            if (choice == "replace")
                return ConflictResolution{ConflictAction::Replace, {}};
            if (choice == "rename")
                return ConflictResolution{ConflictAction::Rename, "renamed-import.txt"};
            if (choice == "loop")
                return ConflictResolution{ConflictAction::Rename, "main.txt"};
            if (choice == "invalid-name")
                return ConflictResolution{ConflictAction::Rename, "../bad.txt"};
            return ConflictResolution{};
        };
    }
    QStringList ids{"sentinel"};
    QString error;
    QVector<ObjectInput> inputs{
        {"first.txt", ObjectType::Text, "first"}, {"main.txt", ObjectType::Text, "replacement"}};
    if (choice == "cancel-after-replace")
        inputs.prepend(ObjectInput{"main.txt", ObjectType::Text, "staged replacement"});
    const bool success = session.importObjects(inputs, ids, error, resolver);
    QVERIFY(correctContext);
    if (choice == "rename" || choice == "replace") {
        QVERIFY2(success, qPrintable(error));
        QCOMPARE(ids.size(), 2);
        QCOMPARE(decisions, 1);
        QVERIFY(session.canUndoFileAction());
        if (choice == "replace") {
            QCOMPARE(ids[1], main);
            QCOMPARE(invalidated.count(), 1);
            QCOMPARE(session.objectSession(main)->data(), QByteArray("replacement"));
        } else {
            QVERIFY(ids[1] != main);
            QCOMPARE(session.objectSession(main).get(), original.get());
            QCOMPARE(invalidated.count(), 0);
        }
        QVERIFY(session.undoFileAction(error));
        QCOMPARE(snapshot(session), before);
        QCOMPARE(session.objectSession(main).get(), original.get());
        QVERIFY(document->isUndoAvailable());
    } else {
        QVERIFY(!success);
        QVERIFY(!error.isEmpty());
        QCOMPARE(ids, QStringList{"sentinel"});
        QCOMPARE(snapshot(session), before);
        QCOMPARE(session.revision(), revision);
        QCOMPARE(invalidated.count(), 0);
        QVERIFY(!session.canUndoFileAction());
        QVERIFY(document->isUndoAvailable());
    }
}

void MultiDocumentSessionTests::renameOpenObject()
{
    MultiDocumentSession session;
    const auto main = session.manifest().mainObjectId;
    auto content = session.objectSession(main);
    auto *document = text(session, main);
    append(document, "draft");
    QTextCursor selection(document);
    selection.setPosition(1);
    selection.setPosition(4, QTextCursor::KeepAnchor);
    const auto token = content->generation();
    QStringList ids;
    QString error;
    QVERIFY(session.importObjects(
        {{"ref.txt", ObjectType::Text, "<include href=\"main.txt\">"}}, ids, error));
    QVERIFY(session.renameObject(main, "chapters/renamed.txt", error));
    QCOMPARE(text(session, main), document);
    QCOMPARE(selection.selectedText(), QStringLiteral("raf"));
    QCOMPARE(session.manifest().mainObjectId, main);
    QCOMPARE(session.objectSession(ids.first())->data(), QByteArray("<include href=\"main.txt\">"));
    QVERIFY(content->acceptsResult(token));
    QVERIFY(session.undoFileAction(error));
    MultiDocument model;
    QVERIFY(session.snapshot(model, error));
    QCOMPARE(model.object(main)->metadata.path, QStringLiteral("main.txt"));
    QVERIFY(document->isUndoAvailable());
    QVERIFY(session.redoFileAction(error));
    QVERIFY(session.snapshot(model, error));
    QCOMPARE(model.object(main)->metadata.path, QStringLiteral("chapters/renamed.txt"));
}

void MultiDocumentSessionTests::renameConflict_data()
{
    QTest::addColumn<int>("choice");
    QTest::newRow("rename") << int(ConflictAction::Rename);
    QTest::newRow("replace") << int(ConflictAction::Replace);
    QTest::newRow("cancel") << int(ConflictAction::Cancel);
}

void MultiDocumentSessionTests::renameConflict()
{
    QFETCH(int, choice);
    MultiDocumentSession session;
    QString target;
    QString error;
    QVERIFY(session.createObject("target.txt", ObjectType::Text, target, error));
    const auto main = session.manifest().mainObjectId;
    auto moved = session.objectSession(main);
    auto overwritten = session.objectSession(target);
    append(text(session, main), "moved draft");
    append(text(session, target), "target draft");
    QVERIFY(session.setMainObjectId(target, error));
    const auto before = snapshot(session);
    const auto result = session.renameObject(
        main, "target.txt", error, [choice](const ObjectInput &, const ObjectMetadata &) {
            return ConflictResolution{ConflictAction(choice), "alternate.txt"};
        });
    if (ConflictAction(choice) == ConflictAction::Cancel) {
        QVERIFY(!result);
        QCOMPARE(snapshot(session), before);
        QVERIFY(overwritten->isActive());
        return;
    }
    QVERIFY2(result, qPrintable(error));
    QCOMPARE(session.objectSession(main).get(), moved.get());
    QVERIFY(moved->isActive());
    if (ConflictAction(choice) == ConflictAction::Replace) {
        QVERIFY(!session.objectSession(target));
        QVERIFY(!overwritten->isActive());
        QVERIFY(session.manifest().mainObjectId.isEmpty());
    }
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(snapshot(session), before);
    QCOMPARE(session.objectSession(target).get(), overwritten.get());
    QVERIFY(text(session, target)->isUndoAvailable());
}

void MultiDocumentSessionTests::deleteRetainsTextUndo()
{
    MultiDocumentSession session;
    const auto main = session.manifest().mainObjectId;
    auto content = session.objectSession(main);
    auto *document = text(session, main);
    append(document, "one");
    append(document, "two");
    document->undo();
    QCOMPARE(content->data(), QByteArray("one"));
    QVERIFY(document->isUndoAvailable());
    QVERIFY(document->isRedoAvailable());
    const auto oldToken = content->generation();
    QSignalSpy invalidated(content.get(), &ObjectSession::invalidated);
    QString error;
    QVERIFY(session.removeObject(main, error));
    QVERIFY(!content->acceptsResult(oldToken));
    QCOMPARE(invalidated.count(), 1);
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(text(session, main), document);
    QVERIFY(!content->acceptsResult(oldToken));
    QVERIFY(content->acceptsResult(content->generation()));
    document->redo();
    QCOMPARE(content->data(), QByteArray("onetwo"));
    QVERIFY(session.redoFileAction(error));
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(content->data(), QByteArray("onetwo"));
    QCOMPARE(invalidated.count(), 2);
    document->undo();
    QCOMPARE(content->data(), QByteArray("one"));
}

void MultiDocumentSessionTests::replaceRetainsVersions_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("text") << int(ObjectType::Text);
    QTest::newRow("image") << int(ObjectType::Image);
}

void MultiDocumentSessionTests::replaceRetainsVersions()
{
    QFETCH(int, type);
    MultiDocumentSession session;
    QStringList ids;
    QString error;
    QVERIFY(session.importObjects(
        {{"object", ObjectType(type), "original"}, {"other.bin", ObjectType::Binary, "unchanged"}},
        ids,
        error));
    const auto id = ids.first();
    auto original = session.objectSession(id);
    QTextDocument *oldText = nullptr;
    if (isTextObject(ObjectType(type))) {
        oldText = text(session, id);
        append(oldText, " unsaved");
    }
    const auto oldData = original->data();
    QVERIFY(session.replaceObject(id, ObjectType(type), "replacement", error));
    auto replacement = session.objectSession(id);
    QVERIFY(replacement != original);
    QVERIFY(!original->isActive());
    if (oldText)
        append(text(session, id), " new draft");
    const auto newData = replacement->data();
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.objectSession(id).get(), original.get());
    QCOMPARE(original->data(), oldData);
    if (oldText) {
        QCOMPARE(text(session, id), oldText);
        QVERIFY(oldText->isUndoAvailable());
    }
    QVERIFY(session.redoFileAction(error));
    QCOMPARE(session.objectSession(id).get(), replacement.get());
    QCOMPARE(replacement->data(), newData);
    QCOMPARE(session.objectSession(ids[1])->data(), QByteArray("unchanged"));
}

void MultiDocumentSessionTests::selectionHistory()
{
    MultiDocumentSession session;
    const auto initial = session.manifest();
    QString html;
    QString css;
    QString error;
    QVERIFY(session.createObject("other.html", ObjectType::Html, html, error));
    QVERIFY(session.createObject("other.css", ObjectType::Css, css, error));
    QVERIFY(session.setMainObjectId(html, error));
    QVERIFY(session.setStyleSheetObjectId(css, error));
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.manifest().styleSheetObjectId, initial.styleSheetObjectId);
    QVERIFY(session.redoFileAction(error));
    QCOMPARE(session.manifest().styleSheetObjectId, css);
    const auto selected = snapshot(session);
    QVERIFY(!session.setMainObjectId(css, error));
    QVERIFY(!session.setStyleSheetObjectId(html, error));
    QVERIFY(!session.setMainObjectId("missing", error));
    QCOMPARE(snapshot(session), selected);
    QVERIFY(session.removeObject(html, error));
    QVERIFY(session.manifest().mainObjectId.isEmpty());
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.manifest().mainObjectId, html);
    QVERIFY(session.replaceObject(css, ObjectType::Image, "image", error));
    QVERIFY(session.manifest().styleSheetObjectId.isEmpty());
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.manifest().styleSheetObjectId, css);
    QCOMPARE(snapshot(session), selected);
    QVERIFY(session.setMainObjectId({}, error));
    QVERIFY(session.setStyleSheetObjectId({}, error));
    QVERIFY(session.manifest().mainObjectId.isEmpty());
    QVERIFY(session.manifest().styleSheetObjectId.isEmpty());
}

void MultiDocumentSessionTests::independentBranchesAndLifetime()
{
    MultiDocumentSession session;
    QString error;
    QString first;
    QString second;
    QVERIFY(session.createObject("first.txt", ObjectType::Text, first, error));
    auto *document = text(session, first);
    append(document, "text history");
    document->undo();
    QVERIFY(document->isRedoAvailable());
    QVERIFY(session.createObject("second.txt", ObjectType::Text, second, error));
    std::weak_ptr<ObjectSession> removed = session.objectSession(second);
    QVERIFY(session.undoFileAction(error));
    QVERIFY(!removed.expired());
    QVERIFY(session.canRedoFileAction());
    const auto redoText = session.redoFileActionText();
    QVERIFY(session.renameObject(first, "first.txt", error));
    QVERIFY(session.replaceObject(first, ObjectType::Text, {}, error));
    QCOMPARE(session.redoFileActionText(), redoText);
    document->redo();
    QVERIFY(session.canRedoFileAction());
    document->undo();
    QVERIFY(session.renameObject(first, "renamed.txt", error));
    QVERIFY(!session.canRedoFileAction());
    QVERIFY(removed.expired());
    QVERIFY(document->isRedoAvailable());
    document->redo();
    QCOMPARE(document->toPlainText(), QStringLiteral("text history"));
}

void MultiDocumentSessionTests::dirtyAcrossBothHistories()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    ArchiveStore store;
    QString error;
    const auto path = directory.filePath("dirty.zip");
    QVERIFY(session.save(path, store, error));
    const auto main = session.manifest().mainObjectId;
    auto *document = text(session, main);
    append(document, "changed");
    QVERIFY(session.isModified());
    QVERIFY(session.renameObject(main, "renamed.txt", error));
    QVERIFY(session.save(path, store, error));
    QVERIFY(!session.isModified());
    QVERIFY(!document->isModified());
    QVERIFY(document->isUndoAvailable());
    QVERIFY(session.canUndoFileAction());
    document->undo();
    QVERIFY(session.isModified());
    QVERIFY(session.undoFileAction(error));
    QVERIFY(session.isModified());
    document->redo();
    QVERIFY(session.isModified());
    QVERIFY(session.redoFileAction(error));
    QVERIFY(!session.isModified());

    QVERIFY(session.removeObject(main, error));
    QVERIFY(session.save(path, store, error));
    QVERIFY(!session.isModified());
    QVERIFY(session.undoFileAction(error));
    QVERIFY(session.isModified());
    QVERIFY(session.isObjectModified(main));
    QCOMPARE(document->toPlainText(), QStringLiteral("changed"));
    QVERIFY(session.redoFileAction(error));
    QVERIFY(!session.isModified());
    const auto css = session.manifest().styleSheetObjectId;
    auto *style = text(session, css);
    append(style, "p { color: red; }");
    QVERIFY(session.isModified());
    style->undo();
    QVERIFY(!session.isModified());
}

void MultiDocumentSessionTests::saveFailures_data()
{
    QTest::addColumn<QString>("failure");
    for (const auto &kind : QStringList{"commit", "cancel", "open"})
        QTest::newRow(qPrintable(kind)) << kind;
}

void MultiDocumentSessionTests::saveFailures()
{
    QFETCH(QString, failure);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    const auto original = directory.filePath("original.zip");
    const auto other = directory.filePath("other.zip");
    QString error;
    QVERIFY(session.save(original, ArchiveStore(), error));
    const auto originalBytes = readFile(original);
    QVERIFY(writeFile(other, "existing destination"));
    const auto main = session.manifest().mainObjectId;
    auto *document = text(session, main);
    append(document, "unsaved");
    QVERIFY(session.renameObject(main, "renamed.txt", error));
    const auto before = snapshot(session);
    const auto revision = session.revision();
    const auto label = session.undoFileActionText();
    if (failure == "commit")
        QVERIFY(!session.save(other, failingStore(), error));
    else if (failure == "cancel")
        QVERIFY(!session.save(other, ArchiveStore(), error, [] { return true; }));
    else
        QVERIFY(!session.save(directory.filePath("missing/fail.zip"), ArchiveStore(), error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(snapshot(session), before);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(session.filePath(), original);
    QCOMPARE(readFile(original), originalBytes);
    QCOMPARE(readFile(other), QByteArray("existing destination"));
    QCOMPARE(session.undoFileActionText(), label);
    QVERIFY(session.isModified());
    QVERIFY(document->isModified());
    QVERIFY(session.undoFileAction(error));
    document->undo();
    QVERIFY(!session.isModified());
    QVERIFY(session.canRedoFileAction());
    QVERIFY(document->isRedoAvailable());
}

void MultiDocumentSessionTests::exportCurrentDraft()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    QString error;
    const auto zip = directory.filePath("source.zip");
    const auto output = directory.filePath("export.txt");
    QVERIFY(session.save(zip, ArchiveStore(), error));
    const auto main = session.manifest().mainObjectId;
    append(text(session, main), "draft\n");
    QVERIFY(session.renameObject(main, "draft.txt", error));
    const auto before = snapshot(session);
    const auto label = session.undoFileActionText();
    QSignalSpy changes(&session, &MultiDocumentSession::storageStateChanged);
    QVERIFY(session.exportObject(output, main, ArchiveStore(), error));
    QCOMPARE(readFile(output), QByteArray("draft\n"));
    QVERIFY(session.isModified());
    QCOMPARE(session.filePath(), zip);
    QCOMPARE(session.undoFileActionText(), label);
    QCOMPARE(changes.count(), 0);
    QVERIFY(!session.exportObject(output, main, failingStore(), error));
    QVERIFY(!session.exportObject(output, main, ArchiveStore(), error, [] { return true; }));
    QCOMPARE(readFile(output), QByteArray("draft\n"));
    QCOMPARE(snapshot(session), before);
}

void MultiDocumentSessionTests::transactionalLoad()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    QString error;
    const auto path = directory.filePath("good.zip");
    QVERIFY(session.save(path, ArchiveStore(), error));
    const auto main = session.manifest().mainObjectId;
    auto old = session.objectSession(main);
    const auto token = old->generation();
    append(text(session, main), "unsaved");
    QVERIFY(session.renameObject(main, "renamed.txt", error));
    const auto before = snapshot(session);
    const auto bad = directory.filePath("bad.zip");
    QVERIFY(writeFile(bad, "not a zip"));
    QVERIFY(!session.load(bad, ArchiveStore(), error));
    QVERIFY(!session.load(path, ArchiveStore(), error, [] { return true; }));
    QCOMPARE(snapshot(session), before);
    QCOMPARE(session.filePath(), path);
    QVERIFY(session.canUndoFileAction());
    QVERIFY(old->acceptsResult(token));
    QVERIFY(session.load(path, ArchiveStore(), error));
    QVERIFY(!session.isModified());
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.canRedoFileAction());
    QVERIFY(!old->isActive());
    QVERIFY(!old->acceptsResult(token));
    QCOMPARE(old->data(), QByteArray("unsaved"));
    QVERIFY(session.objectSession(main) != old);
    QVERIFY(session.objectSession(main)->data().isEmpty());
}

void MultiDocumentSessionTests::saveWhileTextChanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocumentSession session;
    QString error;
    const auto main = session.manifest().mainObjectId;
    auto *document = text(session, main);
    append(document, "captured");
    bool edited = false;
    bool reentrantRejected = false;
    const auto path = directory.filePath("snapshot.zip");
    QVERIFY(session.save(path, ArchiveStore(), error, [&] {
        if (!edited) {
            append(document, " later");
            edited = true;
            QString nestedError;
            reentrantRejected = !session.renameObject(main, "reentrant.txt", nestedError)
                                && !nestedError.isEmpty();
        }
        return false;
    }));
    QVERIFY(edited);
    QVERIFY(reentrantRejected);
    MultiDocument saved;
    QVERIFY(ArchiveStore().load(path, saved, error));
    QCOMPARE(saved.object(main)->data, QByteArray("captured"));
    QCOMPARE(session.objectSession(main)->data(), QByteArray("captured later"));
    QVERIFY(session.isModified());
    document->undo();
    QVERIFY(!session.isModified());
    document->redo();
    QVERIFY(session.isModified());
}

void MultiDocumentSessionTests::textBytes_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>("valid");
    QTest::newRow("lf") << QByteArray("one\ntwo\n") << true;
    QTest::newRow("crlf") << QByteArray("one\r\ntwo\r\n") << true;
    QTest::newRow("mixed") << QByteArray("one\r\ntwo\n") << true;
    QTest::newRow("bom") << (QByteArray::fromHex("efbbbf") + "text\n") << true;
    QTest::newRow("nbsp") << QString::fromUtf8("a\u00a0b\n").toUtf8() << true;
    QTest::newRow("sanskrit") << QString::fromUtf8("धर्मः\nśāntiḥ\n").toUtf8() << true;
    QTest::newRow("invalid") << QByteArray("\xff", 1) << false;
    QTest::newRow("incomplete") << QByteArray("\xe2\x82", 2) << false;
}

void MultiDocumentSessionTests::textBytes()
{
    QFETCH(QByteArray, data);
    QFETCH(bool, valid);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocument model;
    QHash<QString, QByteArray> bytes;
    for (const auto &object : model.objects())
        bytes.insert(
            object.metadata.path, object.metadata.type == ObjectType::Text ? data : object.data);
    QString error;
    QVERIFY(MultiDocument::fromManifest(model.manifest(), bytes, model, error));
    const auto path = directory.filePath("text.zip");
    QVERIFY(ArchiveStore().save(path, model, error));
    MultiDocumentSession session;
    QVERIFY(session.load(path, ArchiveStore(), error));
    const auto main = session.manifest().mainObjectId;
    auto content = session.objectSession(main);
    auto *document = content->textDocument(error);
    QCOMPARE(document != nullptr, valid);
    QCOMPARE(content->data(), data);
    QVERIFY(!session.isModified());
    const auto exported = directory.filePath("export");
    QVERIFY(session.exportObject(exported, main, ArchiveStore(), error));
    QCOMPARE(readFile(exported), data);
    if (!valid) {
        QVERIFY(!content->textDocument(error));
        QVERIFY(error.contains("UTF-8"));
        return;
    }
    append(document, "added\n");
    auto normalized = document->toPlainText();
    if (data.contains("\r\n"))
        normalized.replace("\n", "\r\n");
    QCOMPARE(content->data(), normalized.toUtf8());
    QVERIFY(session.isModified());
    document->undo();
    QCOMPARE(content->data(), data);
    QVERIFY(!session.isModified());
    QVERIFY(session.save(path, ArchiveStore(), error));
    QVERIFY(document->isRedoAvailable());
    document->redo();
    QVERIFY(session.isModified());
}

void MultiDocumentSessionTests::rejectedActions_data()
{
    QTest::addColumn<QString>("kind");
    for (const auto &kind : QStringList{
             "remove-missing",
             "rename-missing",
             "replace-missing",
             "escape",
             "reserved",
             "prefix",
             "invalid-type",
             "binary-create",
             "oversized"})
        QTest::newRow(qPrintable(kind)) << kind;
}

void MultiDocumentSessionTests::rejectedActions()
{
    QFETCH(QString, kind);
    MultiDocumentSession session;
    QString error;
    QString first;
    QVERIFY(session.createObject("keep.txt", ObjectType::Text, first, error));
    QVERIFY(session.undoFileAction(error));
    const auto redoLabel = session.redoFileActionText();
    const auto before = snapshot(session);
    const auto main = session.manifest().mainObjectId;
    auto content = session.objectSession(main);
    const auto token = content->generation();
    QString id = "sentinel";
    QStringList ids{"sentinel"};
    bool result = true;
    if (kind == "remove-missing")
        result = session.removeObject("missing", error);
    else if (kind == "rename-missing")
        result = session.renameObject("missing", "new.txt", error);
    else if (kind == "replace-missing")
        result = session.replaceObject("missing", ObjectType::Text, "new", error);
    else if (kind == "escape")
        result = session.renameObject(main, "../escape", error);
    else if (kind == "reserved")
        result = session.createObject("manifest.json", ObjectType::Text, id, error);
    else if (kind == "prefix")
        result = session.createObject("main.txt/child", ObjectType::Text, id, error);
    else if (kind == "invalid-type")
        result = session.replaceObject(main, ObjectType(99), {}, error);
    else if (kind == "binary-create")
        result = session.createObject("new.bin", ObjectType::Binary, id, error);
    else if (kind == "oversized")
        result = session.importObjects(
            {{"large", ObjectType::Binary, QByteArray(DocumentLimits::maxObjectBytes + 1, 'x')}},
            ids,
            error);
    QVERIFY(!result);
    QVERIFY(!error.isEmpty());
    QCOMPARE(snapshot(session), before);
    QCOMPARE(id, QStringLiteral("sentinel"));
    QCOMPARE(ids, QStringList{"sentinel"});
    QCOMPARE(session.redoFileActionText(), redoLabel);
    QVERIFY(session.canRedoFileAction());
    QVERIFY(content->acceptsResult(token));
}

void MultiDocumentSessionTests::appearanceAndDestruction()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    auto session = std::make_unique<MultiDocumentSession>();
    QString error;
    QVERIFY(session->save(directory.filePath("appearance.zip"), ArchiveStore(), error));
    const auto main = session->manifest().mainObjectId;
    auto content = session->objectSession(main);
    auto *document = text(*session, main);
    auto font = document->defaultFont();
    font.setPointSizeF(18.5);
    document->setDefaultFont(font);
    document->setTextWidth(200);
    QVERIFY(!session->isModified());
    QVERIFY(!session->canUndoFileAction());
    const auto token = content->generation();
    QSignalSpy invalidated(content.get(), &ObjectSession::invalidated);
    session.reset();
    QVERIFY(!content->acceptsResult(token));
    QCOMPARE(invalidated.count(), 1);
    QPointer<QTextDocument> retained(document);
    QVERIFY(retained);
    content.reset();
    QVERIFY(retained.isNull());
}

QTEST_MAIN(MultiDocumentSessionTests)
