#include "multidocumentuitests.h"

#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/multidocumenttab.h"
#include <QAction>
#include <QComboBox>
#include <QDataStream>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTextCursor>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipnewinfo.h>

using namespace multidocument;

ShellAtomicOutput::ShellAtomicOutput(const QString &path, bool failCommit)
    : output(createAtomicOutput(path))
    , failCommit(failCommit)
{}

bool ShellAtomicOutput::open(QString &error)
{
    return output->open(error);
}

QIODevice &ShellAtomicOutput::device()
{
    return output->device();
}

bool ShellAtomicOutput::commit(QString &error)
{
    if (failCommit) {
        error = QStringLiteral("Injected archive commit failure");
        return false;
    }
    return output->commit(error);
}

void ShellAtomicOutput::cancel()
{
    output->cancel();
}

QAction *MultiDocumentUiTests::action(MainWindow &window, const char *name)
{
    auto *result = window.findChild<QAction *>(name);
    if (!result)
        qFatal("Missing action: %s", name);
    return result;
}

QTabWidget *MultiDocumentUiTests::tabs(MainWindow &window)
{
    auto *result = window.findChild<QTabWidget *>("documentTabs");
    if (!result)
        qFatal("Missing tab container");
    return result;
}

MultiDocumentEditor *MultiDocumentUiTests::currentMultiDocument(MainWindow &window)
{
    auto *tab = window.currentDocumentTab();
    return tab ? qobject_cast<MultiDocumentEditor *>(tab->widget()) : nullptr;
}

MultiDocument MultiDocumentUiTests::fixture()
{
    MultiDocument document;
    QString id;
    QString error;
    if (!document.addObject(
            QString::fromUtf8("texts/संस्कृत.txt"),
            ObjectType::Text,
            QString::fromUtf8("धर्मः\nśāntiḥ\n").toUtf8(),
            id,
            error)
        || !document.addObject(
            "images/pixel.png",
            ObjectType::Image,
            QByteArray::fromBase64(
                "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/"
                "x8AAwMCAO+jpusAAAAASUVORK5CYII="),
            id,
            error)
        || !document.addObject(
            "audio/clip.wav", ObjectType::Audio, QByteArray("RIFF\0audio", 10), id, error)
        || !document.addObject(
            "data/unknown.bin", ObjectType::Binary, QByteArray("\0\xff\x80", 3), id, error)
        || !document.addObject("part.html", ObjectType::Html, "<p>source</p>\r\n", id, error)) {
        qFatal("Could not create fixture: %s", qPrintable(error));
    }
    QHash<QString, QByteArray> bytes;
    for (const auto &object : document.objects())
        bytes.insert(object.metadata.path, object.data);
    bytes["main.txt"] = "Untouched\r\n>>\r\nnever run this\r\n==macro\r\nold\r\n##\r\n";
    if (!MultiDocument::fromManifest(document.manifest(), bytes, document, error))
        qFatal("Could not restore fixture");
    return document;
}

QByteArray MultiDocumentUiTests::snapshot(const MultiDocument &document)
{
    QByteArray json;
    QString error;
    if (!document.manifest().toJson(json, error))
        qFatal("Invalid fixture");
    QByteArray result;
    QDataStream stream(&result, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : document.objects()) {
        stream << quint32(object.data.size());
        stream.writeRawData(object.data.constData(), object.data.size());
    }
    return result;
}

QByteArray MultiDocumentUiTests::snapshot(const MultiDocumentEditor &editor)
{
    MultiDocument document;
    QString error;
    if (!editor.documentSession().snapshot(document, error))
        qFatal("Invalid UI snapshot: %s", qPrintable(error));
    return snapshot(document);
}

QByteArray MultiDocumentUiTests::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Could not read fixture");
    return file.readAll();
}

bool MultiDocumentUiTests::writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

bool MultiDocumentUiTests::writeZip(
    const QString &path,
    const MultiDocument &document,
    bool omitManifest,
    bool futureVersion,
    bool omitObject)
{
    QuaZip archive(path);
    archive.setUtf8Enabled(true);
    if (!archive.open(QuaZip::mdCreate))
        return false;
    if (!omitManifest) {
        QByteArray json;
        QString error;
        if (!document.manifest().toJson(json, error))
            return false;
        if (futureVersion) {
            auto root = QJsonDocument::fromJson(json).object();
            root.insert("version", 2);
            json = QJsonDocument(root).toJson();
        }
        QuaZipFile entry(&archive);
        if (!entry.open(QIODevice::WriteOnly, QuaZipNewInfo("manifest.json"))
            || entry.write(json) != json.size())
            return false;
        entry.close();
        if (entry.getZipError() != ZIP_OK)
            return false;
    }
    for (const auto &object : document.objects()) {
        if (omitObject && object.metadata.id == document.mainObjectId())
            continue;
        QuaZipFile entry(&archive);
        if (!entry.open(QIODevice::WriteOnly, QuaZipNewInfo(object.metadata.path))
            || entry.write(object.data) != object.data.size())
            return false;
        entry.close();
        if (entry.getZipError() != ZIP_OK)
            return false;
    }
    archive.close();
    return archive.getZipError() == ZIP_OK;
}

ShellDialogTrace MultiDocumentUiTests::driveDialogs(
    const std::function<void()> &operation,
    QMessageBox::StandardButton answer,
    const QString &filePath)
{
    ShellDialogTrace trace;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *modal = QApplication::activeModalWidget();
        if (auto *file = qobject_cast<QFileDialog *>(modal)) {
            ++trace.files;
            trace.suffix = file->defaultSuffix();
            file->setOption(QFileDialog::DontConfirmOverwrite);
            if (filePath.isEmpty())
                file->reject();
            else {
                file->selectFile(filePath);
                QMetaObject::invokeMethod(file, "accept", Qt::DirectConnection);
            }
        } else if (auto *message = qobject_cast<QMessageBox *>(modal)) {
            ++trace.messages;
            const auto choice = message->standardButtons().testFlag(QMessageBox::Save)
                                    ? answer
                                    : QMessageBox::Ok;
            if (auto *button = message->button(choice))
                button->click();
            else
                message->reject();
        }
    });
    driver.start(1);
    operation();
    driver.stop();
    return trace;
}

void MultiDocumentUiTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
}

void MultiDocumentUiTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentUiTests::newShellAndScreenshot()
{
    MainWindow window;
    window.show();
    auto *simple = window.currentDocumentTab()->activeEditor();
    simple->insertPlainText("Existing editor text");
    simple->selectAll();
    action(window, "newMultiDocumentAction")->trigger();
    auto *editor = currentMultiDocument(window);
    QVERIFY(editor);
    const auto &session = editor->documentSession();
    const auto manifest = session.manifest();
    QCOMPARE(
        session.objectSession(manifest.styleSheetObjectId)->data(),
        QByteArray(
            "body { font-family: sans-serif; }\n"
            "p { margin-top: 6px; margin-bottom: 6px; }\n"
            ".devanagari { font-size: 18pt; }\n"));
    QVERIFY(!session.canUndoFileAction());
    QVERIFY(!session.canRedoFileAction());
    auto *tab = window.currentDocumentTab();
    QVERIFY(qobject_cast<MultiDocumentTab *>(tab));
    QCOMPARE(tabs(window)->count(), 2);
    QVERIFY(tab->isModified());
    QVERIFY(tab->documentPath().isEmpty());
    QVERIFY(tabs(window)->tabText(1).endsWith(" *"));
    QVERIFY(!tab->activeEditor());
    QVERIFY(tab->textEditors().isEmpty());
    QCOMPARE(window.findChildren<Editor *>().size(), 1);
    auto *local = editor->findChild<QToolBar *>("multiDocumentToolbar");
    auto *objects = editor->findChild<QComboBox *>("multiDocumentObjectSelector");
    auto *files = editor->findChild<QTreeWidget *>("multiDocumentFiles");
    QVERIFY(local);
    QVERIFY(objects);
    QVERIFY(files);
    QCOMPARE(objects->count(), 2);
    QCOMPARE(files->topLevelItemCount(), 2);
    QCOMPARE(files->editTriggers(), QAbstractItemView::NoEditTriggers);
    QCOMPARE(editor->findChild<QStackedWidget *>("multiDocumentPages")->count(), 1);
    QCOMPARE(files->topLevelItem(0)->text(0), QStringLiteral("main.txt"));
    QCOMPARE(files->topLevelItem(0)->text(2), QStringLiteral("Main document"));
    objects->setCurrentIndex(1);
    QCOMPARE(files->currentItem()->data(0, Qt::UserRole), objects->currentData());
    files->setCurrentItem(files->topLevelItem(0));
    QCOMPARE(objects->currentIndex(), 0);
    editor->showFiles();
    QVERIFY(editor->findChild<QAction *>("multiDocumentOverallViewAction")->isEnabled());
    for (const auto *name :
         {"undoAction", "cutAction", "runMacroAction", "lineWrapAction", "normalSizeAction"})
        QVERIFY2(!action(window, name)->isEnabled(), name);
    QVERIFY(action(window, "saveAction")->isEnabled());
    QVERIFY(action(window, "newMultiDocumentAction")->shortcuts().isEmpty());
    QCOMPARE(simple->textCursor().selectedText(), QStringLiteral("Existing editor text"));
    QTest::qWait(50);
    QVERIFY(window.grab().save("toylisp-multidocument-screenshot.png"));
    window.resize(760, 620);
    QTest::qWait(20);
    QVERIFY(window.grab().save("toylisp-multidocument-narrow-screenshot.png"));
    tabs(window)->setCurrentIndex(0);
    QVERIFY(action(window, "cutAction")->isEnabled());
    QCOMPARE(simple->toPlainText(), QStringLiteral("Existing editor text"));
}

void MultiDocumentUiTests::saveNew_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("default-suffix") << QStringLiteral("document");
    QTest::newRow("zip") << QStringLiteral("document.zip");
    QTest::newRow("other-extension") << QStringLiteral("document.bundle");
}

void MultiDocumentUiTests::saveNew()
{
    QFETCH(QString, name);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MainWindow window;
    action(window, "newMultiDocumentAction")->trigger();
    auto *editor = currentMultiDocument(window);
    const auto before = snapshot(*editor);
    const auto chosen = directory.filePath(name);
    const auto expected = name.contains('.') ? chosen : chosen + ".zip";
    const auto trace
        = driveDialogs([&] { action(window, "saveAction")->trigger(); }, QMessageBox::Cancel, chosen);
    QCOMPARE(trace.files, 1);
    QCOMPARE(trace.suffix, QStringLiteral("zip"));
    QVERIFY(QFile::exists(expected));
    QCOMPARE(window.currentDocumentTab()->documentPath(), expected);
    QVERIFY(!window.currentDocumentTab()->isModified());
    QCOMPARE(tabs(window)->tabToolTip(1), expected);
    MultiDocument saved;
    QString error;
    QVERIFY2(ArchiveStore().load(expected, saved, error), qPrintable(error));
    QCOMPARE(snapshot(saved), before);
    action(window, "closeAction")->trigger();
    QCOMPARE(tabs(window)->count(), 1);
    QVERIFY2(window.openDocument(expected, error), qPrintable(error));
    QVERIFY(currentMultiDocument(window));
    QCOMPARE(snapshot(*currentMultiDocument(window)), before);
}

void MultiDocumentUiTests::ordinaryTextStillWorks()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("text-without-extension");
    MainWindow window;
    auto *simple = window.currentDocumentTab()->activeEditor();
    simple->insertPlainText("PK ordinary text\n");
    const auto trace
        = driveDialogs([&] { action(window, "saveAction")->trigger(); }, QMessageBox::Cancel, path);
    QCOMPARE(trace.suffix, QString());
    QVERIFY(QFile::exists(path));
    QCOMPARE(readFile(path), QByteArray("PK ordinary text\n"));
    action(window, "newMultiDocumentAction")->trigger();
    QString error;
    QVERIFY(window.openDocument(path, error));
    QCOMPARE(window.currentDocumentTab()->activeEditor(), simple);
    action(window, "closeAction")->trigger();
    QVERIFY(window.openDocument(path, error));
    QVERIFY(window.currentDocumentTab()->activeEditor());
    QCOMPARE(
        window.currentDocumentTab()->activeEditor()->toPlainText(),
        QStringLiteral("PK ordinary text\n"));
}

void MultiDocumentUiTests::archiveRoundTrip_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("zip") << QStringLiteral("source.zip");
    QTest::newRow("uppercase") << QStringLiteral("source.ZIP");
    QTest::newRow("signature-with-text-extension") << QStringLiteral("source.txt");
}

void MultiDocumentUiTests::archiveRoundTrip()
{
    QFETCH(QString, name);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto source = fixture();
    const auto path = directory.filePath(name);
    QString error;
    QVERIFY(ArchiveStore().save(path, source, error));
    MainWindow window;
    const auto trace
        = driveDialogs([&] { action(window, "openAction")->trigger(); }, QMessageBox::Cancel, path);
    QCOMPARE(trace.files, 1);
    QCOMPARE(trace.messages, 0);
    auto *editor = currentMultiDocument(window);
    QVERIFY(editor);
    QCOMPARE(snapshot(*editor), snapshot(source));
    QVERIFY(!window.currentDocumentTab()->isModified());
    QCOMPARE(tabs(window)->count(), 2);
    QVERIFY(window.openDocument(path, error));
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(currentMultiDocument(window), editor);
    auto *files = editor->findChild<QTreeWidget *>("multiDocumentFiles");
    QCOMPARE(files->topLevelItemCount(), source.objects().size());
    QVERIFY(window.findChild<QLabel *>("macroStatus")->text().isEmpty());
    QVERIFY(window.findChild<QLabel *>("lookupStatus")->text().isEmpty());
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().isEmpty());
    QCOMPARE(window.findChildren<Editor *>().size(), 1);
    auto &session = editor->documentSession();
    auto *text = session.objectSession(source.mainObjectId())->textDocument(error);
    QVERIFY(text);
    QTextCursor cursor(text);
    cursor.movePosition(QTextCursor::End);
    cursor.insertText("unsaved draft\n");
    auto *objects = editor->findChild<QComboBox *>("multiDocumentObjectSelector");
    objects->setCurrentIndex(objects->findData(source.styleSheetObjectId()));
    QVERIFY(session.renameObject(source.styleSheetObjectId(), "styles/theme.css", error));
    QCOMPARE(objects->currentText(), QStringLiteral("styles/theme.css"));
    QVERIFY(window.currentDocumentTab()->isModified());
    const auto current = snapshot(*editor);
    action(window, "saveAction")->trigger();
    QVERIFY(!window.currentDocumentTab()->isModified());
    QVERIFY(session.canUndoFileAction());
    QVERIFY(text->isUndoAvailable());
    MultiDocument saved;
    QVERIFY(ArchiveStore().load(path, saved, error));
    QCOMPARE(snapshot(saved), current);
    for (const auto &object : source.objects()) {
        if (object.metadata.type == ObjectType::Image || object.metadata.type == ObjectType::Audio
            || object.metadata.type == ObjectType::Binary)
            QCOMPARE(saved.object(object.metadata.id)->data, object.data);
    }
}

void MultiDocumentUiTests::saveAs_data()
{
    QTest::addColumn<QString>("mode");
    for (const auto &mode : QStringList{"success", "cancel", "commit-failure"})
        QTest::newRow(qPrintable(mode)) << mode;
}

void MultiDocumentUiTests::saveAs()
{
    QFETCH(QString, mode);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    bool fail = false;
    ArchiveStore store(
        [&fail](const QString &path) { return std::make_unique<ShellAtomicOutput>(path, fail); });
    EvaluatorRegistry registry;
    MainWindow window;
    auto *editor = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry, store));
    auto *tab = new MultiDocumentTab(*editor, "Test MultiDocument");
    window.addDocumentTab(tab);
    const auto original = directory.filePath("original.zip");
    const auto other = directory.filePath("other.zip");
    QString error;
    QVERIFY(tab->save(original, error));
    const auto originalBytes = readFile(original);
    const QByteArray keep("existing target must survive");
    if (mode == "commit-failure")
        QVERIFY(writeFile(other, keep));
    QStringList ids;
    QVERIFY(editor->documentSession().importObjects(
        {{"new.txt", ObjectType::Text, "new draft"}, {"audio.bin", ObjectType::Audio, "audio"}},
        ids,
        error));
    const auto before = snapshot(*editor);
    fail = mode == "commit-failure";
    const auto trace = driveDialogs(
        [&] { action(window, "saveAsAction")->trigger(); },
        QMessageBox::Cancel,
        mode == "cancel" ? QString() : other);
    QCOMPARE(trace.files, 1);
    QCOMPARE(readFile(original), originalBytes);
    QCOMPARE(snapshot(*editor), before);
    QVERIFY(editor->documentSession().canUndoFileAction());
    if (mode == "success") {
        QCOMPARE(tab->documentPath(), other);
        QVERIFY(!tab->isModified());
        MultiDocument saved;
        QVERIFY(ArchiveStore().load(other, saved, error));
        QCOMPARE(snapshot(saved), before);
    } else {
        QCOMPARE(tab->documentPath(), original);
        QVERIFY(tab->isModified());
        if (mode == "commit-failure") {
            QCOMPARE(trace.messages, 1);
            QCOMPARE(readFile(other), keep);
            QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")
                        ->toPlainText()
                        .contains("Save failed"));
        } else
            QVERIFY(!QFile::exists(other));
    }
}

void MultiDocumentUiTests::closeDocument_data()
{
    QTest::addColumn<QString>("mode");
    for (const auto &mode :
         QStringList{"cancel", "discard", "save", "save-failure", "new-save", "new-cancel-name"})
        QTest::newRow(qPrintable(mode)) << mode;
}

void MultiDocumentUiTests::closeDocument()
{
    QFETCH(QString, mode);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    bool fail = false;
    EvaluatorRegistry registry;
    MainWindow window;
    ArchiveStore store(
        [&fail](const QString &path) { return std::make_unique<ShellAtomicOutput>(path, fail); });
    auto *editor = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry, store));
    auto *tab = new MultiDocumentTab(*editor, "Test MultiDocument");
    window.addDocumentTab(tab);
    const auto path = directory.filePath("close.zip");
    QString error;
    if (!mode.startsWith("new-"))
        QVERIFY(tab->save(path, error));
    QStringList ids;
    QVERIFY(editor->documentSession().importObjects(
        {{"a.txt", ObjectType::Text, "a draft"}, {"b.txt", ObjectType::Text, "b draft"}},
        ids,
        error));
    const auto before = snapshot(*editor);
    fail = mode == "save-failure";
    const auto answer = mode == "discard"  ? QMessageBox::Discard
                        : mode == "cancel" ? QMessageBox::Cancel
                                           : QMessageBox::Save;
    QPointer<QWidget> closing(editor);
    const auto trace = driveDialogs(
        [&] { action(window, "closeAction")->trigger(); },
        answer,
        mode == "new-save" ? path : QString());
    QVERIFY(trace.messages >= 1);
    if (mode == "cancel" || mode == "save-failure" || mode == "new-cancel-name") {
        QCOMPARE(tabs(window)->count(), 2);
        QVERIFY(closing);
        QCOMPARE(snapshot(*editor), before);
        QVERIFY(tab->isModified());
        if (mode == "new-cancel-name") {
            QVERIFY(tab->documentPath().isEmpty());
            QVERIFY(!QFile::exists(path));
        }
    } else {
        QCOMPARE(tabs(window)->count(), 1);
        QTRY_VERIFY(closing.isNull());
        if (mode != "discard") {
            MultiDocument saved;
            QVERIFY(ArchiveStore().load(path, saved, error));
            QCOMPARE(snapshot(saved), before);
        }
    }
}

void MultiDocumentUiTests::failedOpen_data()
{
    QTest::addColumn<QString>("mode");
    for (const auto &mode : QStringList{
             "not-zip",
             "missing-manifest",
             "future-version",
             "missing-object",
             "truncated",
             "invalid-text"})
        QTest::newRow(qPrintable(mode)) << mode;
}

void MultiDocumentUiTests::failedOpen()
{
    QFETCH(QString, mode);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath(mode == "invalid-text" ? "bad.txt" : "bad.zip");
    const auto document = fixture();
    QVERIFY(writeZip(
        path,
        document,
        mode == "missing-manifest",
        mode == "future-version",
        mode == "missing-object"));
    if (mode == "not-zip")
        QVERIFY(writeFile(path, "not a zip"));
    else if (mode == "truncated") {
        auto bytes = readFile(path);
        bytes.chop(22);
        QVERIFY(writeFile(path, bytes));
    } else if (mode == "invalid-text")
        QVERIFY(writeFile(path, QByteArray("\xff", 1)));
    MainWindow window;
    auto *simple = window.currentDocumentTab()->activeEditor();
    simple->insertPlainText("keep this draft");
    action(window, "newMultiDocumentAction")->trigger();
    auto *editor = currentMultiDocument(window);
    auto *objects = editor->findChild<QComboBox *>("multiDocumentObjectSelector");
    objects->setCurrentIndex(1);
    const auto selected = objects->currentData();
    const auto before = snapshot(*editor);
    const auto fileBytes = readFile(path);
    auto *originalTab = window.currentDocumentTab();
    const auto trace
        = driveDialogs([&] { action(window, "openAction")->trigger(); }, QMessageBox::Cancel, path);
    QCOMPARE(trace.files, 1);
    QCOMPARE(trace.messages, 1);
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(window.currentDocumentTab(), originalTab);
    QCOMPARE(snapshot(*editor), before);
    QCOMPARE(objects->currentData(), selected);
    QCOMPARE(simple->toPlainText(), QStringLiteral("keep this draft"));
    QVERIFY(simple->document()->isModified());
    QCOMPARE(readFile(path), fileBytes);
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains(path));
}

void MultiDocumentUiTests::emptyArchive()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocument document;
    auto manifest = document.manifest();
    manifest.objects.clear();
    manifest.mainObjectId.clear();
    manifest.styleSheetObjectId.clear();
    QString error;
    QVERIFY(MultiDocument::fromManifest(manifest, {}, document, error));
    const auto path = directory.filePath("empty.zip");
    QVERIFY(ArchiveStore().save(path, document, error));
    MainWindow window;
    QVERIFY(window.openDocument(path, error));
    auto *editor = currentMultiDocument(window);
    QVERIFY(editor);
    QCOMPARE(editor->findChild<QTreeWidget *>("multiDocumentFiles")->topLevelItemCount(), 0);
    QVERIFY(!editor->findChild<QComboBox *>("multiDocumentObjectSelector")->isEnabled());
    QCOMPARE(snapshot(*editor), snapshot(document));
    QVERIFY(!window.currentDocumentTab()->isModified());
    action(window, "saveAction")->trigger();
    QVERIFY(!window.currentDocumentTab()->isModified());
}

void MultiDocumentUiTests::applicationClose()
{
    MainWindow window;
    window.show();
    auto *simple = window.currentDocumentTab()->activeEditor();
    simple->insertPlainText("plain draft");
    action(window, "newMultiDocumentAction")->trigger();
    auto *editor = currentMultiDocument(window);
    const auto before = snapshot(*editor);
    bool closed = true;
    const auto trace = driveDialogs([&] { closed = window.close(); }, QMessageBox::Cancel);
    QCOMPARE(trace.messages, 1);
    QVERIFY(!closed);
    QVERIFY(window.isVisible());
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(snapshot(*editor), before);
    QCOMPARE(simple->toPlainText(), QStringLiteral("plain draft"));
}

QTEST_MAIN(MultiDocumentUiTests)
