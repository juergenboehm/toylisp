#include "widgettests.h"

#include "multidocument/imageview.h"
#include "multidocument/overallview.h"
#include <QAction>
#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTextCursor>

using namespace multidocument;

QByteArray MemoryStateStorage::load(const QString &key) const
{
    return values.value(key);
}

bool MemoryStateStorage::save(const QString &key, const QByteArray &data, QString &error)
{
    if (fail) {
        error = "Recorded local settings failure.";
        return false;
    }
    values.insert(key, data);
    return true;
}

MultiDocument WidgetTests::fixture()
{
    auto initial = MultiDocument::plainTextTemplate();
    initial.objects[0].data = "Intro <a href='chapter.txt#target'>next</a> "
                              "<a href='https://example.invalid/'>external</a>\n\n"
                              "<include href='part.txt'><img src='picture.png'>";
    initial.objects.append({"part.txt", ObjectType::Text, "Included **literal** text"});
    initial.objects.append({"chapter.txt", ObjectType::Html, "<h2 id='target'>Chapter</h2>"});
    QImage image(4, 3, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    initial.objects.append({"picture.png", ObjectType::Image, bytes});
    MultiDocument result;
    QString error;
    if (!MultiDocument::create(initial, result, error))
        qFatal("%s", qPrintable(error));
    return result;
}

void WidgetTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
}

void WidgetTests::neutralEditorAndResources()
{
    QTemporaryDir archiveDirectory;
    MultiDocumentEditor editor;
    auto &session = editor.documentSession();
    QString error;
    const auto id = session.manifest().mainObjectId;
    QVERIFY(editor.openObject(id, error));
    auto *source = editor.activeEditor();
    QVERIFY(source);
    QCOMPARE(source->metaObject()->className(), "QPlainTextEdit");
    QCOMPARE(source->document(), session.objectSession(id)->textDocument(error));
    source->insertPlainText("literal >> ==macro रामः");
    QVERIFY(editor.save(archiveDirectory.filePath("neutral.zip"), error));
    QVERIFY(!session.isModified());
    editor.showOverallView();
    auto *view = editor.findChild<OverallView *>("multiDocumentOverallView");
    QVERIFY(view);
    QVERIFY(view->prepare());
    QVERIFY(view->browser()->toPlainText().contains("==macro"));
    auto *undo = editor.findChild<QAction *>("multiDocumentUndoFileAction");
    QVERIFY(undo);
    QVERIFY(!undo->icon().isNull());
    QVERIFY(!undo->icon().pixmap(16, 16).isNull());
    QVERIFY(QFile::exists(":/multidocument/icons/file-redo.svg"));
    QVERIFY(
        QDir(settingsDirectory.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
}

void WidgetTests::viewsAndNavigation()
{
    MultiDocumentEditorOptions options;
    options.initialDocument = fixture();
    MultiDocumentEditor editor(nullptr, options);
    editor.resize(700, 500);
    editor.show();
    editor.showOverallView();
    auto *view = editor.findChild<OverallView *>("multiDocumentOverallView");
    QVERIFY(view->prepare());
    auto *document = view->browser()->document();
    QVERIFY(document->toPlainText().contains("Included **literal** text"));
    const auto main = editor.documentSession().manifest().mainObjectId;
    const auto next = QUrl(document->find("next").charFormat().anchorHref());
    const auto external = QUrl(document->find("external").charFormat().anchorHref());
    QString error;
    QVERIFY(editor.followLink(next, error));
    QVERIFY(editor.canNavigateBack());
    QVERIFY(!editor.activeEditor());
    editor.navigateBack();
    QVERIFY(editor.canNavigateForward());
    editor.navigateForward();
    editor.navigateBack();
    int opened = 0;
    editor.setExternalUrlOpener([&](const QUrl &url) {
        ++opened;
        return url == external;
    });
    QVERIFY(editor.followLink(external, error));
    QCOMPARE(opened, 1);
    QCOMPARE(editor.documentSession().manifest().mainObjectId, main);
    const auto imageId = options.initialDocument.objectAtPath("picture.png")->metadata.id;
    QVERIFY(editor.openObject(imageId, error));
    QVERIFY(editor.findChild<ImageView *>());
    QVERIFY(!editor.activeEditor());
    QVERIFY(editor.openObject(main, error));
    QCOMPARE(
        editor.activeEditor()->toPlainText(),
        QString::fromUtf8(options.initialDocument.object(main)->data));
}

void WidgetTests::lastGoodBuildAndRepair()
{
    MultiDocumentEditorOptions options;
    options.initialDocument = fixture();
    MultiDocumentEditor editor(nullptr, options);
    editor.showOverallView();
    auto *view = editor.findChild<OverallView *>("multiDocumentOverallView");
    QVERIFY(view->prepare());
    auto *previous = view->browser()->document();
    QString error;
    const auto id = editor.documentSession().manifest().mainObjectId;
    QVERIFY(editor.openObject(id, error));
    auto *source = editor.activeEditor();
    source->moveCursor(QTextCursor::End);
    source->insertPlainText("<include href='missing.txt'>");
    editor.showOverallView();
    QSignalSpy diagnostics(&editor, &MultiDocumentEditor::diagnostic);
    editor.refreshOverallView();
    QVERIFY(view->isStale());
    QCOMPARE(view->browser()->document(), previous);
    QVERIFY(diagnostics.count() > 0);
    source->undo();
    editor.refreshOverallView();
    QVERIFY(!view->isStale());
    QVERIFY(view->browser()->document()->toPlainText().contains("Intro"));
}

void WidgetTests::localStorageRestore()
{
    QTemporaryDir directory;
    const auto path = directory.filePath("state.zip");
    auto storage = std::make_shared<MemoryStateStorage>();
    MultiDocumentEditorOptions options;
    options.localStateStorage = storage;
    QString error;
    QString id;
    {
        MultiDocumentEditor editor(nullptr, options);
        id = editor.documentSession().manifest().mainObjectId;
        QVERIFY(editor.openObject(id, error));
        auto *source = editor.activeEditor();
        source->insertPlainText("persisted source text");
        editor.activeEditorAdapter()->setTextPointSize(19.25);
        source->setLineWrapMode(QPlainTextEdit::NoWrap);
        auto cursor = source->textCursor();
        cursor.setPosition(3);
        cursor.setPosition(9, QTextCursor::KeepAnchor);
        source->setTextCursor(cursor);
        QVERIFY(editor.save(path, error));
        QCOMPARE(storage->values.size(), 1);
    }
    MultiDocumentEditor restored(nullptr, options);
    QVERIFY(restored.load(path, error));
    restored.show();
    QTRY_VERIFY(restored.activeEditor());
    QCOMPARE(restored.activeEditor()->font().pointSizeF(), 19.25);
    QCOMPARE(restored.activeEditor()->textCursor().anchor(), 3);
    QCOMPARE(restored.activeEditor()->textCursor().position(), 9);
    QCOMPARE(restored.activeEditor()->lineWrapMode(), QPlainTextEdit::NoWrap);
    QVERIFY(!restored.documentSession().isModified());
    QCOMPARE(restored.documentSession().manifest().mainObjectId, id);
    QVERIFY(
        QDir(settingsDirectory.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
}

void WidgetTests::storageFailureIsNotArchiveFailure()
{
    QTemporaryDir directory;
    auto storage = std::make_shared<MemoryStateStorage>();
    storage->fail = true;
    MultiDocumentEditorOptions options;
    options.localStateStorage = storage;
    MultiDocumentEditor editor(nullptr, options);
    QSignalSpy diagnostics(&editor, &MultiDocumentEditor::diagnostic);
    QString error;
    QVERIFY(editor.save(directory.filePath("saved.zip"), error));
    QVERIFY(error.isEmpty());
    QVERIFY(!editor.documentSession().isModified());
    QVERIFY(diagnostics.count() > 0);
    QVERIFY(diagnostics.last().first().toString().contains("Recorded local settings failure"));
    QVERIFY(storage->values.isEmpty());
    storage->fail = false;
    editor.saveDisplayState();
    QCOMPARE(storage->values.size(), 1);
    for (auto it = storage->values.begin(); it != storage->values.end(); ++it)
        it.value() = "corrupt metadata";
    MultiDocumentEditor restored(nullptr, options);
    QVERIFY(restored.load(editor.documentSession().filePath(), error));
    restored.show();
    QTest::qWait(10);
    QVERIFY(!restored.activeEditor());
    QVERIFY(!restored.documentSession().isModified());
}

void WidgetTests::fileSettingsStorage()
{
    QTemporaryDir directory;
    const auto file = directory.filePath("host.ini");
    SettingsStateStorage store(file, QSettings::IniFormat);
    QString error;
    QVERIFY(store.load("missing").isEmpty());
    QVERIFY(store.save("metadata/key", "payload", error));
    QCOMPARE(
        SettingsStateStorage(file, QSettings::IniFormat).load("metadata/key"),
        QByteArray("payload"));
    QVERIFY(
        QDir(settingsDirectory.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
}

QTEST_MAIN(WidgetTests)
