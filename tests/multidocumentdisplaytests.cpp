#include "multidocumentdisplaytests.h"

#include "multidocument/multidocumentsession.h"
#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "widgets/displaystate_p.h"
#include "multidocument/imageview.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/multidocumenttab.h"
#include "multidocument/overallview.h"
#include <QAbstractButton>
#include <QAction>
#include <QBuffer>
#include <QFile>
#include <QFileDialog>
#include <QFontMetricsF>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QTreeWidget>
#include <QUuid>

using namespace multidocument;
using namespace multidocument::detail;

Evaluation DisplayCountingEvaluator::evaluate(const QString &)
{
    ++calls;
    return {true, "must not run"};
}

MultiDocumentEditor *MultiDocumentDisplayTests::newDocument(MainWindow &window)
{
    window.findChild<QAction *>("newMultiDocumentAction")->trigger();
    auto *md = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!md)
        qFatal("Missing MultiDocument");
    return md;
}

MultiDocumentEditor *MultiDocumentDisplayTests::open(MainWindow &window, const QString &path)
{
    QString error;
    if (!window.openDocument(path, error))
        qFatal("Cannot reopen archive: %s", qPrintable(error));
    auto *md = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!md)
        qFatal("Missing reopened MultiDocument");
    return md;
}

QString MultiDocumentDisplayTests::addObject(
    MultiDocumentEditor &editor, const QString &path, ObjectType type, const QByteArray &data)
{
    QStringList ids;
    QString error;
    if (!editor.documentSession().importObjects({{path, type, data}}, ids, error))
        qFatal("Cannot add object fixture");
    return ids.first();
}

QString MultiDocumentDisplayTests::paragraphs(int count)
{
    QString text;
    for (int i = 0; i < count; ++i)
        text += QString("<p>Paragraph %1: several words for local display restoration and wrapping.</p>\n")
                    .arg(i);
    return text;
}

DisplayFixture MultiDocumentDisplayTests::populate(MultiDocumentEditor &editor)
{
    DisplayFixture ids;
    ids.main = editor.documentSession().manifest().mainObjectId;
    ids.css = editor.documentSession().manifest().styleSheetObjectId;
    ids.child = addObject(
        editor, "child.html", ObjectType::Html, ("<h1>Child</h1>" + paragraphs(130)).toUtf8());
    QImage image(1200, 1000, QImage::Format_ARGB32);
    image.fill(QColor("#315d7a"));
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("Cannot create image fixture");
    ids.image = addObject(editor, "image.png", ObjectType::Image, png);
    ids.audio = addObject(editor, "audio.wav", ObjectType::Audio, QByteArray("RIFF\0audio", 10));
    setText(
        editor,
        ids.main,
        "<h1>Main</h1><p><a href='child.html'>Child link</a></p>\n" + paragraphs(150));
    QString css;
    for (int i = 0; i < 100; ++i)
        css += QString("/* CSS line %1 */\n").arg(i);
    setText(editor, ids.css, css);
    return ids;
}

QByteArray MultiDocumentDisplayTests::bytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot read fixture");
    return file.readAll();
}

void MultiDocumentDisplayTests::setText(
    MultiDocumentEditor &editor, const QString &id, const QString &text)
{
    QString error;
    auto *document = editor.documentSession().objectSession(id)->textDocument(error);
    if (!document)
        qFatal("Cannot open source fixture");
    QTextCursor cursor(document);
    cursor.select(QTextCursor::Document);
    cursor.insertText(text);
}

Editor *MultiDocumentDisplayTests::source(MultiDocumentEditor &editor, const QString &id)
{
    QString error;
    if (!editor.openObject(id, error) || !editor.activeEditor())
        qFatal("Cannot activate source fixture");
    return qobject_cast<Editor *>(editor.activeEditor());
}

QString MultiDocumentDisplayTests::key(const QString &path, const QString &id)
{
    return DisplayStateStore::settingsKey(path, id);
}

void MultiDocumentDisplayTests::respond(
    const std::function<void()> &operation, QMessageBox::StandardButton answer, bool cancelFile)
{
    QTimer driver;
    connect(&driver, &QTimer::timeout, [&] {
        if (auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            if (message->standardButtons().testFlag(answer))
                message->button(answer)->click();
            else
                message->button(QMessageBox::Ok)->click();
        } else if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            if (cancelFile)
                dialog->reject();
        }
    });
    driver.start(1);
    operation();
    driver.stop();
}

void MultiDocumentDisplayTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
}

void MultiDocumentDisplayTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentDisplayTests::reopenStates_data()
{
    QTest::addColumn<QString>("kind");
    QTest::newRow("editor-no-wrap") << "editor";
    QTest::newRow("editor-wrap") << "wrapped";
    QTest::newRow("overall") << "overall";
    QTest::newRow("content") << "content";
    QTest::newRow("image") << "image";
    QTest::newRow("files") << "files";
}

void MultiDocumentDisplayTests::reopenStates()
{
    QFETCH(QString, kind);
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("reopen.zip");
    QString error;
    QVERIFY2(md->save(path, error), qPrintable(error));
    const auto archiveBytes = bytes(path);
    auto *css = source(*md, ids.css);
    css->setTextPointSize(15.25);
    css->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    auto cssCursor = css->textCursor();
    cssCursor.setPosition(10);
    cssCursor.setPosition(20, QTextCursor::KeepAnchor);
    css->setTextCursor(cssCursor);
    css->verticalScrollBar()->setValue(20);
    int top = 0;
    QString selection;
    if (kind == "editor" || kind == "wrapped") {
        auto *editor = source(*md, ids.main);
        editor->setTextPointSize(13.75);
        editor->setLineWrapMode(
            kind == "wrapped" ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
        auto cursor = editor->textCursor();
        cursor.setPosition(200);
        cursor.setPosition(220, QTextCursor::KeepAnchor);
        editor->setTextCursor(cursor);
        QTRY_VERIFY(editor->verticalScrollBar()->maximum() > 25);
        editor->verticalScrollBar()->setValue(25);
        QCoreApplication::processEvents();
        top = editor->cursorForPosition(QPoint(0, 0)).position();
        selection = editor->textCursor().selectedText();
    } else if (kind == "overall" || kind == "content") {
        md->showOverallView();
        auto *view = md->findChild<OverallView *>("multiDocumentOverallView");
        if (kind == "content") {
            const QUrl url(
                view->browser()->document()->find("Child link").charFormat().anchorHref());
            QVERIFY2(md->followLink(url, error), qPrintable(error));
            view = qobject_cast<OverallView *>(
                md->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
        }
        auto *browser = view->browser();
        browser->zoomIn(4);
        browser->setTextCursor(browser->document()->find("Paragraph 25"));
        browser->verticalScrollBar()->setValue(250);
        QCoreApplication::processEvents();
        top = browser->cursorForPosition(QPoint(4, 4)).position();
        selection = browser->textCursor().selectedText();
    } else if (kind == "image") {
        QVERIFY(md->openObject(ids.image, error));
        auto *area = qobject_cast<ImageView *>(
                         md->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget())
                         ->findChild<QScrollArea *>();
        QTRY_VERIFY(area->verticalScrollBar()->maximum() > 140);
        area->verticalScrollBar()->setValue(140);
        area->horizontalScrollBar()->setValue(60);
    } else
        QVERIFY(md->openObject(ids.audio, error));
    QVERIFY(!md->documentSession().isModified());
    QPointer<MultiDocumentEditor> previous(md);
    window.findChild<QAction *>("closeAction")->trigger();
    QTRY_VERIFY(previous.isNull());
    QCOMPARE(bytes(path), archiveBytes);
    auto *restored = open(window, path);
    QCoreApplication::processEvents();
    QVERIFY(!restored->documentSession().isModified());
    QVERIFY(!restored->documentSession().canUndoFileAction());
    QCOMPARE(window.currentDocumentTab()->activeMacroCount(), 0);
    QCOMPARE(window.currentDocumentTab()->activeEvaluationCount(), 0);
    if (kind == "editor" || kind == "wrapped") {
        auto *editor = restored->activeEditor();
        QVERIFY(editor);
        QCOMPARE(editor->property("multiDocumentObjectId").toString(), ids.main);
        QCOMPARE(editor->font().pointSizeF(), 13.75);
        QCOMPARE(
            editor->lineWrapMode(),
            kind == "wrapped" ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
        QCOMPARE(editor->textCursor().selectedText(), selection);
        QTRY_COMPARE(editor->cursorForPosition(QPoint(0, 0)).position(), top);
        QCOMPARE(editor->document()->availableUndoSteps(), 0);
        QTRY_COMPARE(QApplication::focusWidget(), editor);
        QCOMPARE(editor->tabStopDistance(), QFontMetricsF(editor->font()).horizontalAdvance(' ') * 4);
    } else if (kind == "overall" || kind == "content") {
        auto *view = qobject_cast<OverallView *>(
            restored->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
        QVERIFY(view);
        QCOMPARE(view->displayedObjectId(), kind == "overall" ? ids.main : ids.child);
        QCOMPARE(view->browser()->font().pointSizeF(), 16.0);
        QCOMPARE(view->browser()->textCursor().selectedText(), selection);
        QTRY_COMPARE(view->browser()->cursorForPosition(QPoint(4, 4)).position(), top);
        QVERIFY(!restored->canNavigateBack());
    } else if (kind == "image") {
        auto *image = qobject_cast<ImageView *>(
            restored->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
        QVERIFY(image);
        auto *area = image->findChild<QScrollArea *>();
        QTRY_COMPARE(area->verticalScrollBar()->value(), 140);
        QTRY_COMPARE(area->horizontalScrollBar()->value(), 60);
    } else {
        auto *files = restored->findChild<QTreeWidget *>("multiDocumentFiles");
        QVERIFY(files->isVisible());
        QCOMPARE(restored->selectedObjectId(), ids.audio);
        QCOMPARE(files->currentItem()->data(0, Qt::UserRole).toString(), ids.audio);
    }
    auto *restoredCss = source(*restored, ids.css);
    QCOMPARE(restoredCss->font().pointSizeF(), 15.25);
    QCOMPARE(restoredCss->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    QCOMPARE(restoredCss->textCursor().position(), 20);
    QCOMPARE(restoredCss->textCursor().anchor(), 10);
    QCOMPARE(restoredCss->document()->availableUndoSteps(), 0);
    QCOMPARE(bytes(path), archiveBytes);
    const auto data = QSettings("ToyLisp", "ToyLisp")
                          .value(key(path, restored->documentSession().manifest().documentId))
                          .toByteArray();
    QVERIFY(!data.contains("Paragraph"));
    QVERIFY(!data.contains("<h1>"));
}

void MultiDocumentDisplayTests::applicationClose()
{
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("application.zip");
    QString error;
    QVERIFY(md->save(path, error));
    auto *editor = source(*md, ids.main);
    editor->setTextPointSize(18.5);
    editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    QVERIFY(window.close());
    MainWindow reopened;
    reopened.show();
    auto *restored = open(reopened, path);
    QTRY_VERIFY(restored->activeEditor());
    QCOMPARE(restored->activeEditor()->font().pointSizeF(), 18.5);
    QCOMPARE(restored->activeEditor()->lineWrapMode(), QPlainTextEdit::WidgetWidth);
}

void MultiDocumentDisplayTests::archiveIdentityAndSaveAs()
{
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto first = directory.filePath("first.zip");
    const auto copy = directory.filePath("copy.zip");
    const auto savedAs = directory.filePath("saved-as.zip");
    QString error;
    QVERIFY(md->save(first, error));
    QVERIFY(QFile::copy(first, copy));
    auto *editor = source(*md, ids.main);
    editor->setTextPointSize(14.25);
    editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    md->saveDisplayState();
    const auto documentId = md->documentSession().manifest().documentId;
    const auto oldProfile = QSettings("ToyLisp", "ToyLisp").value(key(first, documentId));
    QCOMPARE(key(first, documentId), key(directory.filePath("./first.zip"), documentId));
    QVERIFY(
        key(first, documentId) != key(first, QUuid::createUuid().toString(QUuid::WithoutBraces)));
    auto *copied = open(window, copy);
    QVERIFY(!copied->activeEditor());
    auto *copyEditor = source(*copied, ids.main);
    copyEditor->setTextPointSize(21.75);
    copied->saveDisplayState();
    editor->setTextPointSize(19.5);
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    QVERIFY(md->save(savedAs, error));
    QCOMPARE(md->documentSession().filePath(), savedAs);
    QCOMPARE(QSettings("ToyLisp", "ToyLisp").value(key(first, documentId)), oldProfile);
    MainWindow reopenFirst, reopenCopy, reopenSavedAs;
    reopenFirst.show();
    reopenCopy.show();
    reopenSavedAs.show();
    auto *a = open(reopenFirst, first);
    auto *b = open(reopenCopy, copy);
    auto *c = open(reopenSavedAs, savedAs);
    QVERIFY(a->activeEditor());
    QVERIFY(b->activeEditor());
    QVERIFY(c->activeEditor());
    QCOMPARE(a->activeEditor()->font().pointSizeF(), 14.25);
    QCOMPARE(a->activeEditor()->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    QCOMPARE(b->activeEditor()->font().pointSizeF(), 21.75);
    QCOMPARE(c->activeEditor()->font().pointSizeF(), 19.5);
    QCOMPARE(c->activeEditor()->lineWrapMode(), QPlainTextEdit::NoWrap);
    QCOMPARE(a->documentSession().manifest().documentId, b->documentSession().manifest().documentId);
    QCOMPARE(a->documentSession().manifest().documentId, c->documentSession().manifest().documentId);
}

void MultiDocumentDisplayTests::cancelledAndFailedSaveAs()
{
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("original.zip");
    QString error;
    QVERIFY(md->save(path, error));
    const auto documentId = md->documentSession().manifest().documentId;
    const auto before = QSettings("ToyLisp", "ToyLisp").value(key(path, documentId));
    source(*md, ids.main)->setTextPointSize(19);
    respond([&] { window.findChild<QAction *>("saveAsAction")->trigger(); }, QMessageBox::Cancel);
    QCOMPARE(md->documentSession().filePath(), path);
    QCOMPARE(QSettings("ToyLisp", "ToyLisp").value(key(path, documentId)), before);
    const auto failed = directory.filePath("missing-directory/failure.zip");
    QVERIFY(!md->save(failed, error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(md->documentSession().filePath(), path);
    QCOMPARE(QSettings("ToyLisp", "ToyLisp").value(key(path, documentId)), before);
    QVERIFY(!QSettings("ToyLisp", "ToyLisp").contains(key(failed, documentId)));
}

void MultiDocumentDisplayTests::discard_data()
{
    QTest::addColumn<QString>("operation");
    QTest::newRow("unsaved-text") << "text";
    QTest::newRow("unsaved-new-object") << "new";
    QTest::newRow("unsaved-rename") << "rename";
}

void MultiDocumentDisplayTests::discard()
{
    QFETCH(QString, operation);
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("discard.zip");
    QString error;
    QVERIFY(md->save(path, error));
    const auto originalZip = bytes(path);
    QString activeId = ids.main;
    if (operation == "new")
        activeId = addObject(*md, "never-saved.txt", ObjectType::Text, "UNSAVED-CONTENT-SENTINEL");
    auto *editor = source(*md, activeId);
    editor->setTextPointSize(20.5);
    if (operation == "text")
        editor->insertPlainText("UNSAVED-CONTENT-SENTINEL");
    else if (operation == "rename")
        QVERIFY(md->documentSession().renameObject(ids.main, "unsaved-name.txt", error));
    QVERIFY(md->documentSession().isModified());
    respond([&] { window.findChild<QAction *>("closeAction")->trigger(); }, QMessageBox::Discard);
    auto *restored = open(window, path);
    QCoreApplication::processEvents();
    QCOMPARE(bytes(path), originalZip);
    QVERIFY(!restored->documentSession().isModified());
    QVERIFY(!restored->documentSession().canUndoFileAction());
    if (operation == "new") {
        QVERIFY(!restored->documentSession().objectSession(activeId));
        QVERIFY(!restored->activeEditor());
        QVERIFY(restored->findChild<QTreeWidget *>("multiDocumentFiles")->isVisible());
    } else {
        QVERIFY(restored->activeEditor());
        QCOMPARE(restored->activeEditor()->font().pointSizeF(), 20.5);
        QVERIFY(!restored->activeEditor()->toPlainText().contains("UNSAVED-CONTENT-SENTINEL"));
        QCOMPARE(restored->activeEditor()->document()->availableUndoSteps(), 0);
    }
    for (const auto &valueKey : QSettings("ToyLisp", "ToyLisp").allKeys())
        QVERIFY(!QSettings("ToyLisp", "ToyLisp")
                     .value(valueKey)
                     .toByteArray()
                     .contains("UNSAVED-CONTENT-SENTINEL"));
}

void MultiDocumentDisplayTests::cancelledCloseAndApplication()
{
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("cancel.zip");
    QString error;
    QVERIFY(md->save(path, error));
    const auto stateKey = key(path, md->documentSession().manifest().documentId);
    const auto before = QSettings("ToyLisp", "ToyLisp").value(stateKey);
    auto *editor = source(*md, ids.main);
    editor->setTextPointSize(22);
    editor->insertPlainText("unsaved");
    respond([&] { window.findChild<QAction *>("closeAction")->trigger(); }, QMessageBox::Cancel);
    QCOMPARE(window.currentDocumentTab()->widget(), md);
    QCOMPARE(QSettings("ToyLisp", "ToyLisp").value(stateKey), before);
    editor->undo();
    QVERIFY(!md->documentSession().isModified());
    auto *tabs = window.findChild<QTabWidget *>("documentTabs");
    tabs->setCurrentIndex(0);
    window.currentDocumentTab()->activeEditor()->insertPlainText("cancel whole application");
    tabs->tabBar()->moveTab(1, 0);
    respond([&] { QVERIFY(!window.close()); }, QMessageBox::Cancel);
    QVERIFY(window.isVisible());
    QCOMPARE(QSettings("ToyLisp", "ToyLisp").value(stateKey), before);
}

void MultiDocumentDisplayTests::changedObjects_data()
{
    QTest::addColumn<QString>("operation");
    QTest::newRow("removed") << "remove";
    QTest::newRow("changed-type") << "type";
    QTest::newRow("changed-main") << "main";
    QTest::newRow("failed-view") << "view";
    QTest::newRow("shorter-text") << "short";
}

void MultiDocumentDisplayTests::changedObjects()
{
    QFETCH(QString, operation);
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("external-change.zip");
    QString error;
    QVERIFY(md->save(path, error));
    if (operation == "main" || operation == "view")
        md->showOverallView();
    else {
        auto *editor = source(*md, ids.child);
        auto cursor = editor->textCursor();
        cursor.movePosition(QTextCursor::End);
        cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor, 10);
        editor->setTextCursor(cursor);
        editor->setTextPointSize(14);
    }
    window.findChild<QAction *>("closeAction")->trigger();
    MultiDocumentSession external;
    QVERIFY(external.load(path, ArchiveStore(), error));
    if (operation == "remove")
        QVERIFY(external.removeObject(ids.child, error));
    else if (operation == "type")
        QVERIFY(external.replaceObject(ids.child, ObjectType::Binary, "opaque", error));
    else if (operation == "main")
        QVERIFY(external.setMainObjectId(ids.child, error));
    else if (operation == "view")
        QVERIFY(
            external
                .replaceObject(ids.main, ObjectType::Text, "<include href='missing.txt'>", error));
    else
        QVERIFY(external.replaceObject(ids.child, ObjectType::Html, "short", error));
    QVERIFY(external.save(path, ArchiveStore(), error));
    const auto archiveBytes = bytes(path);
    auto *restored = open(window, path);
    QCoreApplication::processEvents();
    QVERIFY(!restored->documentSession().isModified());
    if (operation == "short") {
        auto *editor = restored->activeEditor();
        QVERIFY(editor);
        QCOMPARE(editor->toPlainText(), QStringLiteral("short"));
        QVERIFY(editor->textCursor().position() <= 5);
        QVERIFY(editor->textCursor().anchor() <= 5);
        QCOMPARE(editor->document()->availableUndoSteps(), 0);
        QCOMPARE(editor->font().pointSizeF(), 14.0);
    } else {
        QVERIFY(!restored->activeEditor());
        QVERIFY(restored->findChild<QTreeWidget *>("multiDocumentFiles")->isVisible());
        if (operation == "remove")
            QVERIFY(!restored->documentSession().objectSession(ids.child));
    }
    QCOMPARE(bytes(path), archiveBytes);
}

void MultiDocumentDisplayTests::corruptSettings_data()
{
    QTest::addColumn<QString>("problem");
    for (const auto *problem :
         {"invalid-json",
          "version",
          "foreign-document",
          "foreign-path",
          "unknown-kind",
          "invalid-id",
          "invalid-active",
          "oversized"})
        QTest::newRow(problem) << QString::fromLatin1(problem);
}

void MultiDocumentDisplayTests::corruptSettings()
{
    QFETCH(QString, problem);
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("corrupt.zip");
    QString error;
    QVERIFY(md->save(path, error));
    source(*md, ids.main)->setTextPointSize(17);
    const auto stateKey = key(path, md->documentSession().manifest().documentId);
    window.findChild<QAction *>("closeAction")->trigger();
    auto root = QJsonDocument::fromJson(
                    QSettings("ToyLisp", "ToyLisp").value(stateKey).toByteArray())
                    .object();
    QVERIFY(!root.isEmpty());
    if (problem == "version")
        root["version"] = 999;
    else if (problem == "foreign-document")
        root["documentId"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    else if (problem == "foreign-path")
        root["archive"] = directory.filePath("other.zip");
    else if (problem == "invalid-active")
        root["active"] = 5000;
    else if (problem == "unknown-kind" || problem == "invalid-id") {
        auto pages = root["pages"].toArray();
        const int active = root["active"].toInt();
        auto page = pages[active].toObject();
        page[problem == "unknown-kind" ? "kind" : "objectId"] = "unrecognized";
        pages[active] = page;
        root["pages"] = pages;
    }
    QByteArray corrupt = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (problem == "invalid-json")
        corrupt = "{broken json";
    else if (problem == "oversized")
        corrupt = QByteArray(4 * 1024 * 1024 + 1, 'x');
    QSettings("ToyLisp", "ToyLisp").setValue(stateKey, corrupt);
    const auto zip = bytes(path);
    auto *restored = open(window, path);
    QCoreApplication::processEvents();
    QVERIFY(!restored->activeEditor());
    QVERIFY(restored->findChild<QTreeWidget *>("multiDocumentFiles")->isVisible());
    QCOMPARE(bytes(path), zip);
    QVERIFY(!restored->documentSession().isModified());
}

void MultiDocumentDisplayTests::stalePositionsAreClamped()
{
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto main = md->documentSession().manifest().mainObjectId;
    setText(*md, main, "short");
    const auto path = directory.filePath("clamped.zip");
    QString error;
    QVERIFY(md->save(path, error));
    source(*md, main);
    const auto stateKey = key(path, md->documentSession().manifest().documentId);
    window.findChild<QAction *>("closeAction")->trigger();
    auto root = QJsonDocument::fromJson(
                    QSettings("ToyLisp", "ToyLisp").value(stateKey).toByteArray())
                    .object();
    auto pages = root["pages"].toArray();
    const int active = root["active"].toInt();
    auto page = pages[active].toObject();
    auto position = page["position"].toObject();
    position["cursor"] = 1e100;
    position["anchor"] = -50;
    position["x"] = 1e100;
    position["y"] = 1e100;
    position["pointSize"] = 1e100;
    page["position"] = position;
    pages[active] = page;
    root["pages"] = pages;
    QSettings("ToyLisp", "ToyLisp")
        .setValue(stateKey, QJsonDocument(root).toJson(QJsonDocument::Compact));
    auto *restored = open(window, path);
    QTRY_VERIFY(restored->activeEditor());
    auto *editor = restored->activeEditor();
    QCOMPARE(editor->font().pointSizeF(), 96.0);
    QCOMPARE(editor->textCursor().position(), 5);
    QCOMPARE(editor->textCursor().anchor(), 0);
    QVERIFY(editor->verticalScrollBar()->value() <= editor->verticalScrollBar()->maximum());
    QVERIFY(!restored->documentSession().isModified());
}

void MultiDocumentDisplayTests::deferredRestoreRespectsNewInput_data()
{
    QTest::addColumn<QString>("input");
    QTest::newRow("cursor-and-zoom") << "cursor";
    QTest::newRow("wrap") << "wrap";
    QTest::newRow("scroll") << "scroll";
    QTest::newRow("page") << "page";
}

void MultiDocumentDisplayTests::deferredRestoreRespectsNewInput()
{
    QFETCH(QString, input);
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    const auto path = directory.filePath("deferred.zip");
    QString error;
    QVERIFY(md->save(path, error));
    auto *editor = source(*md, ids.main);
    auto cursor = editor->textCursor();
    cursor.setPosition(400);
    editor->setTextCursor(cursor);
    window.findChild<QAction *>("closeAction")->trigger();
    auto *restored = open(window, path);
    QVERIFY(restored->activeEditor());
    auto *newEditor = qobject_cast<Editor *>(restored->activeEditor());
    int scroll = 0;
    if (input == "cursor") {
        cursor = newEditor->textCursor();
        cursor.setPosition(1);
        newEditor->setTextCursor(cursor);
        newEditor->setTextPointSize(20);
    } else if (input == "wrap")
        newEditor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    else if (input == "scroll") {
        newEditor->verticalScrollBar()->triggerAction(QAbstractSlider::SliderSingleStepAdd);
        scroll = newEditor->verticalScrollBar()->value();
    } else
        restored->showFiles();
    QCoreApplication::processEvents();
    if (input == "cursor") {
        QCOMPARE(newEditor->textCursor().position(), 1);
        QCOMPARE(newEditor->font().pointSizeF(), 20.0);
    } else if (input == "wrap")
        QCOMPARE(newEditor->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    else if (input == "scroll")
        QCOMPARE(newEditor->verticalScrollBar()->value(), scroll);
    else
        QVERIFY(!restored->activeEditor());
}

void MultiDocumentDisplayTests::simpleTabsKeepDefaults()
{
    QTemporaryDir directory;
    const auto path = directory.filePath("plain.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("plain text\nsecond line"), qint64(22));
    file.close();
    MainWindow window;
    window.show();
    QString error;
    QVERIFY(window.openDocument(path, error));
    auto *editor = window.currentDocumentTab()->activeEditor();
    editor->setTextPointSize(23);
    editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    window.findChild<QAction *>("closeAction")->trigger();
    QVERIFY(window.openDocument(path, error));
    editor = window.currentDocumentTab()->activeEditor();
    QCOMPARE(editor->font().pointSizeF(), 12.0);
    QCOMPARE(editor->lineWrapMode(), QPlainTextEdit::NoWrap);
    window.findChild<QAction *>("newTextAction")->trigger();
    QCOMPARE(window.currentDocumentTab()->activeEditor()->font().pointSizeF(), 12.0);
    QCOMPARE(window.currentDocumentTab()->activeEditor()->lineWrapMode(), QPlainTextEdit::NoWrap);
    QVERIFY(!window.findChild<QAction *>("navigateBackAction")->isEnabled());
}

void MultiDocumentDisplayTests::restorationDoesNotRunJobs()
{
    EvaluatorRegistry registry;
    QList<DisplayCountingEvaluator *> counters;
    for (const auto *name : {"arith", "macro", "sanskrit"}) {
        auto evaluator = std::make_unique<DisplayCountingEvaluator>();
        counters.append(evaluator.get());
        registry.addEvaluator(name, std::move(evaluator));
    }
    QTemporaryDir directory;
    MainWindow window;
    window.show();
    auto *md = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry));
    window.addDocumentTab(new MultiDocumentTab(*md, "Restore jobs fixture"));
    const auto main = md->documentSession().manifest().mainObjectId;
    setText(
        *md,
        main,
        ">>\ninput\n==macro\nStored macro output\n##\n\n"
        ">>\ninput\n==sanskrit\nStored lookup\n##\n\n"
        "<a href='https://example.invalid/'>External</a>");
    const auto path = directory.filePath("jobs.zip");
    QString error;
    QVERIFY(md->save(path, error));
    md->showOverallView();
    window.findChild<QAction *>("closeAction")->trigger();
    auto *restored = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry));
    int externalCalls = 0;
    restored->setExternalUrlOpener([&externalCalls](const QUrl &) {
        ++externalCalls;
        return true;
    });
    QVERIFY(restored->load(path, error));
    window.addDocumentTab(new MultiDocumentTab(*restored, "Restored fixture"));
    QCoreApplication::processEvents();
    auto *view = qobject_cast<OverallView *>(
        restored->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
    QVERIFY(view);
    QVERIFY(view->browser()->toPlainText().contains("Stored macro output"));
    QCOMPARE(externalCalls, 0);
    for (auto *counter : counters)
        QCOMPARE(counter->calls, 0);
    QVERIFY(!restored->documentSession().isModified());
}

void MultiDocumentDisplayTests::settingsFailureDoesNotFailSave()
{
    QTemporaryDir directory;
    MainWindow window;
    auto *md = newDocument(window);
    populate(*md);
    const auto blocked = directory.filePath("settings-blocker");
    QFile file(blocked);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocked);
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, blocked);
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    QString error;
    const auto path = directory.filePath("still-saved.zip");
    const bool saved = md->save(path, error);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QVERIFY2(saved, qPrintable(error));
    QVERIFY(QFile::exists(path));
    QVERIFY(!md->documentSession().isModified());
    QVERIFY(!diagnostics.isEmpty());
    QVERIFY(diagnostics.first().first().toString().contains("local display"));
}

QTEST_MAIN(MultiDocumentDisplayTests)
