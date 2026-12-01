#include "multidocumentacceptancetests.h"

#include "multidocument/archivestore.h"
#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "widgets/displaystate_p.h"
#include "multidocument/imageview.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "multidocument/overallview.h"
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextTable>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>

using namespace multidocument;
using namespace multidocument::detail;

QAction *MultiDocumentAcceptanceTests::action(QObject &owner, const char *name)
{
    auto *result = owner.findChild<QAction *>(name);
    if (!result)
        qFatal("Missing acceptance action: %s", name);
    return result;
}

QByteArray MultiDocumentAcceptanceTests::read(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot read acceptance fixture: %s", qPrintable(path));
    return file.readAll();
}

bool MultiDocumentAcceptanceTests::write(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

bool MultiDocumentAcceptanceTests::stageFiles(const QString &directory)
{
    const auto fixtures = QFINDTESTDATA("fixtures/multidocument/acceptance");
    if (fixtures.isEmpty())
        return false;
    for (const auto &name : QDir(fixtures).entryList(QDir::Files)) {
        if (!QFile::copy(QDir(fixtures).filePath(name), QDir(directory).filePath(name)))
            return false;
    }
    const auto report = QFINDTESTDATA("fixtures/multidocument/verse-python-mw.txt");
    const auto wav = QByteArray::fromHex(
                         "524946462c00000057415645666d74201000000001000100401f0000"
                         "401f0000010008006461746108000000")
                     + QByteArray(8, char(0x80));
    return QFile::copy(report, QDir(directory).filePath("verse-report.txt"))
           && write(QDir(directory).filePath("audio.wav"), wav)
           && write(QDir(directory).filePath("opaque.bin"), QByteArray("\0\xffM14\0", 6));
}

void MultiDocumentAcceptanceTests::respond(
    const std::function<void()> &operation, AcceptanceDialogPlan &plan)
{
    QTimer driver;
    connect(&driver, &QTimer::timeout, [&] {
        auto *modal = QApplication::activeModalWidget();
        if (!modal)
            return;
        if (auto *file = qobject_cast<QFileDialog *>(modal)) {
            file->setOption(QFileDialog::DontConfirmOverwrite);
            if (plan.files.isEmpty()) {
                ++plan.unexpected;
                file->reject();
                return;
            }
            file->selectFile(plan.files.first());
            if (plan.files.size() > 1) {
                QStringList quoted;
                for (const auto &path : plan.files)
                    quoted.append('"' + path + '"');
                file->findChild<QLineEdit *>("fileNameEdit")->setText(quoted.join(' '));
            }
            QMetaObject::invokeMethod(file, "accept", Qt::DirectConnection);
        } else if (auto *input = qobject_cast<QInputDialog *>(modal)) {
            input->setTextValue(plan.path);
            input->accept();
        } else if (modal->objectName() == "multiDocumentNewFileDialog") {
            modal->findChild<QLineEdit *>("newObjectPath")->setText(plan.path);
            auto *type = modal->findChild<QComboBox *>("newObjectType");
            type->setCurrentIndex(type->findData(int(plan.type)));
            QMetaObject::invokeMethod(modal, "accept", Qt::DirectConnection);
        } else if (auto *message = qobject_cast<QMessageBox *>(modal)) {
            if (message->objectName() == "multiDocumentConflictDialog") {
                ++plan.conflicts;
                for (auto *button : message->buttons()) {
                    if (button->text() == "Replace") {
                        button->click();
                        return;
                    }
                }
            } else if (message->standardButtons().testFlag(plan.answer)) {
                message->button(plan.answer)->click();
                return;
            }
            ++plan.unexpected;
            message->reject();
        } else {
            ++plan.unexpected;
            qobject_cast<QDialog *>(modal)->reject();
        }
    });
    driver.start(1);
    operation();
}

ObjectMetadata MultiDocumentAcceptanceTests::object(MultiDocumentEditor &editor, const QString &path)
{
    for (const auto &metadata : editor.documentSession().manifest().objects) {
        if (metadata.path == path)
            return metadata;
    }
    qFatal("Missing acceptance object: %s", qPrintable(path));
}

void MultiDocumentAcceptanceTests::selectFile(MultiDocumentEditor &editor, const QString &id)
{
    editor.showFiles();
    auto *files = editor.findChild<QTreeWidget *>("multiDocumentFiles");
    for (int i = 0; i < files->topLevelItemCount(); ++i) {
        auto *item = files->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toString() == id) {
            files->setCurrentItem(item);
            return;
        }
    }
    qFatal("Cannot select acceptance file");
}

Editor *MultiDocumentAcceptanceTests::source(MultiDocumentEditor &editor, const QString &id)
{
    QString error;
    if (!editor.openObject(id, error) || !editor.activeEditor())
        qFatal("Cannot open acceptance source: %s", qPrintable(error));
    return qobject_cast<Editor *>(editor.activeEditor());
}

void MultiDocumentAcceptanceTests::replaceText(Editor &editor, const QString &text)
{
    auto cursor = editor.textCursor();
    cursor.select(QTextCursor::Document);
    cursor.insertText(text);
    editor.setTextCursor(cursor);
}

void MultiDocumentAcceptanceTests::appendText(Editor &editor, const QString &text)
{
    auto cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(text);
    editor.setTextCursor(cursor);
}

void MultiDocumentAcceptanceTests::evaluate(Editor &editor, const QString &marker)
{
    auto cursor = editor.document()->find(marker);
    if (cursor.isNull())
        qFatal("Missing acceptance evaluation marker");
    cursor.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(cursor);
    QTest::keyClick(&editor, Qt::Key_Return);
}

OverallView *MultiDocumentAcceptanceTests::currentView(MultiDocumentEditor &editor)
{
    auto *view = qobject_cast<OverallView *>(
        editor.findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
    if (!view)
        qFatal("Missing acceptance content view");
    return view;
}

void MultiDocumentAcceptanceTests::follow(MultiDocumentEditor &editor, const QString &label)
{
    auto *view = currentView(editor);
    const auto cursor = view->browser()->document()->find(label);
    const auto href = cursor.charFormat().anchorHref();
    if (href.isEmpty()
        || !QMetaObject::invokeMethod(view->browser(), "anchorClicked", Q_ARG(QUrl, QUrl(href))))
        qFatal("Cannot follow acceptance link: %s", qPrintable(label));
}

QByteArray MultiDocumentAcceptanceTests::snapshot(MultiDocumentEditor &editor)
{
    MultiDocument model;
    QString error;
    QByteArray json;
    if (!editor.documentSession().snapshot(model, error) || !model.manifest().toJson(json, error))
        qFatal("Cannot capture acceptance snapshot");
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream << json;
    // ZIP preserves zero bytes equally for null and non-null empty QByteArray values.
    for (const auto &entry : model.objects()) {
        stream << quint32(entry.data.size());
        stream.writeRawData(entry.data.constData(), entry.data.size());
    }
    return bytes;
}

bool MultiDocumentAcceptanceTests::screenshot(MainWindow &window, const QString &name)
{
    QCoreApplication::processEvents();
    return window.grab().save("toylisp-multidocument-acceptance-" + name + ".png");
}

void MultiDocumentAcceptanceTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings settings("ToyLisp", "ToyLisp");
    QVERIFY(QDir::cleanPath(settings.fileName()).startsWith(settingsDirectory.path() + '/'));
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
    python = QStandardPaths::findExecutable("python3");
    QVERIFY2(!python.isEmpty(), "M14 macro acceptance requires Python 3 on PATH");
}

void MultiDocumentAcceptanceTests::init()
{
    QSettings settings("ToyLisp", "ToyLisp");
    settings.clear();
    settings.setValue("sanskrit/pythonInterpreter", python);
}

void MultiDocumentAcceptanceTests::completeWorkflow_data()
{
    QTest::addColumn<QString>("mainPath");
    QTest::addColumn<QString>("mode");
    QTest::newRow("text-main") << "lesson.txt" << "text";
    QTest::newRow("html-main") << "alternative.html" << "html";
}

void MultiDocumentAcceptanceTests::completeWorkflow()
{
    QFETCH(QString, mainPath);
    QFETCH(QString, mode);
    QTemporaryDir inputs;
    QVERIFY(stageFiles(inputs.path()));
    const QDir files(inputs.path());
    MainWindow window(inputs.path());
    window.resize(1150, 840);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *tabs = window.findChild<QTabWidget *>("documentTabs");
    auto *plain = window.currentDocumentTab()->activeEditor();
    replaceText(*plain, ">>\nm14value = 17\n==arith");
    evaluate(*plain, "==arith");
    QVERIFY(plain->toPlainText().contains("\n17\n##"));
    appendText(*plain, "\n\nalpha");
    QCoreApplication::processEvents();
    plain->setTextCursor(plain->document()->find("alpha"));
    QTRY_VERIFY(action(window, "runMacroAction")->isEnabled());
    action(window, "runMacroAction")->trigger();
    QTRY_VERIFY2(
        plain->toPlainText().contains("ALPHA [M14]"),
        qPrintable(
            plain->toPlainText()
            + "\nOutput: " + window.findChild<QPlainTextEdit *>("outputPane")->toPlainText()));

    AcceptanceDialogPlan plan;
    plan.files = QStringList{files.filePath("plain.txt")};
    respond([&] { action(window, "saveAsAction")->trigger(); }, plan);
    QVERIFY(!plain->document()->isModified());
    action(window, "newMultiDocumentAction")->trigger();
    auto *md = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    QVERIFY(md);
    const auto originalCss = md->documentSession().manifest().styleSheetObjectId;
    plan.path = "draft.txt";
    respond([&] { action(*md, "multiDocumentNewFileAction")->trigger(); }, plan);
    auto *draft = qobject_cast<Editor *>(md->activeEditor());
    QVERIFY(draft);
    const auto draftId = object(*md, "draft.txt").id;
    replaceText(*draft, ">>\nm14value + 4\n==arith");
    evaluate(*draft, "==arith");
    QVERIFY(draft->toPlainText().contains("\n21\n##"));
    appendText(*draft, "\n\n>>\nbeta\n==macro");
    evaluate(*draft, "==macro");
    QTRY_VERIFY(draft->toPlainText().contains("BETA [M14]"));
    action(window, "undoAction")->trigger();
    QVERIFY(!draft->toPlainText().contains("BETA [M14]"));
    action(window, "redoAction")->trigger();
    QVERIFY(draft->toPlainText().contains("BETA [M14]"));
    plan.path = "scratch/calculations.txt";
    respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
    QCOMPARE(object(*md, plan.path).id, draftId);
    QCOMPARE(md->activeEditor(), draft);

    plan.files.clear();
    for (const auto *name :
         {"lesson.txt",
          "alternative.html",
          "appendix.html",
          "chapter.txt",
          "verse-report.txt",
          "style.css",
          "card.svg",
          "audio.wav",
          "opaque.bin"})
        plan.files.append(files.filePath(name));
    respond([&] { action(*md, "multiDocumentImportAction")->trigger(); }, plan);
    QCOMPARE(plan.conflicts, 1);
    QCOMPARE(plan.unexpected, 0);
    QCOMPARE(object(*md, "style.css").id, originalCss);
    const auto mainId = object(*md, mainPath).id;
    const auto chapterId = object(*md, "chapter.txt").id;
    const auto imageId = object(*md, "card.svg").id;
    const auto appendixId = object(*md, "appendix.html").id;
    QCOMPARE(object(*md, "audio.wav").type, ObjectType::Audio);
    QCOMPARE(object(*md, "opaque.bin").type, ObjectType::Binary);
    selectFile(*md, chapterId);
    plan.path = "notes/chapter.txt";
    respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
    selectFile(*md, imageId);
    plan.path = "images/card.svg";
    respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
    selectFile(*md, mainId);
    action(*md, "multiDocumentSetMainAction")->trigger();
    selectFile(*md, originalCss);
    action(*md, "multiDocumentSetStyleAction")->trigger();
    QCOMPARE(md->documentSession().manifest().mainObjectId, mainId);
    QCOMPARE(md->documentSession().manifest().styleSheetObjectId, originalCss);
    for (const auto *name : {"multiDocumentUndoFileAction", "multiDocumentRedoFileAction"})
        QVERIFY(action(*md, name)->shortcuts().isEmpty());

    auto *chapter = source(*md, chapterId);
    const auto oldChapter = chapter->toPlainText();
    appendText(*chapter, "\n<p>Bearbeitete Hilfsdatei</p>\n");
    action(window, "undoAction")->trigger();
    QCOMPARE(chapter->toPlainText(), oldChapter);
    action(window, "redoAction")->trigger();
    QVERIFY(chapter->toPlainText().contains("Bearbeitete Hilfsdatei"));
    auto *css = source(*md, originalCss);
    appendText(*css, "\n/* Im Subeditor bearbeitet. */\n");
    css->setTextPointSize(15.25);
    action(window, "lineWrapAction")->trigger();
    css->setTextCursor(css->document()->find(".note"));
    QVERIFY(css->lineWrapMode() == QPlainTextEdit::WidgetWidth);
    const auto sourceBeforeView = snapshot(*md);
    md->showOverallView();
    auto *overall = currentView(*md);
    QVERIFY2(!overall->isStale(), qPrintable(overall->errorMessage()));
    auto *browser = overall->browser();
    QVERIFY(browser->toPlainText().contains("Bearbeitete Hilfsdatei"));
    QVERIFY(browser->toPlainText().contains("तत्पुरुष"));
    QVERIFY(browser->toPlainText().contains("qualification within that sense; second sense …"));
    QVERIFY2(
        browser->document()->find("first sense").currentTable(), qPrintable(browser->toPlainText()));
    QVERIFY(!browser->toPlainText().contains("==macro"));
    QCOMPARE(snapshot(*md), sourceBeforeView);
    QCOMPARE(window.currentDocumentTab()->activeMacroCount(), 0);
    QCOMPARE(window.currentDocumentTab()->activeEvaluationCount(), 0);
    QVERIFY(screenshot(window, mode + "-overall"));
    if (mode == "text") {
        browser->verticalScrollBar()->setValue(browser->verticalScrollBar()->maximum());
        QVERIFY(screenshot(window, "verse"));
        browser->verticalScrollBar()->setValue(0);
    }

    QStringList external;
    md->setExternalUrlOpener([&](const QUrl &url) {
        external.append(url.toString());
        return true;
    });
    follow(*md, "Externer Testlink");
    QCOMPARE(external, QStringList{"https://www.qt.io/"});
    follow(*md, "Bild öffnen");
    QVERIFY(
        qobject_cast<ImageView *>(
            md->findChild<QStackedWidget *>("multiDocumentPages")->currentWidget()));
    plan.files = QStringList{files.filePath("replacement.svg")};
    respond([&] { action(*md, "multiDocumentReplaceAction")->trigger(); }, plan);
    QCOMPARE(md->documentSession().objectSession(imageId)->data(), read(plan.files.first()));
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(md->documentSession().objectSession(imageId)->data(), read(files.filePath("card.svg")));
    action(*md, "multiDocumentRedoFileAction")->trigger();
    QCOMPARE(md->documentSession().objectSession(imageId)->data(), read(plan.files.first()));
    action(*md, "multiDocumentUndoFileAction")->trigger();
    md->showOverallView();
    QVERIFY(!overall->isStale());
    const auto goodText = browser->toPlainText();
    auto *goodDocument = browser->document();
    selectFile(*md, imageId);
    action(*md, "multiDocumentDeleteAction")->trigger();
    md->showOverallView();
    QVERIFY(overall->isStale());
    QCOMPARE(browser->document(), goodDocument);
    QCOMPARE(browser->toPlainText(), goodText);
    QVERIFY(
        window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains("images/card.svg"));
    if (mode == "text")
        QVERIFY(screenshot(window, "error"));
    action(*md, "multiDocumentUndoFileAction")->trigger();
    action(*md, "multiDocumentRefreshViewAction")->trigger();
    QVERIFY2(!overall->isStale(), qPrintable(overall->errorMessage()));
    QVERIFY(md->documentSession().objectSession(imageId));
    follow(*md, "Audio verwalten");
    QCOMPARE(md->selectedObjectId(), object(*md, "audio.wav").id);
    QVERIFY(md->findChild<QTreeWidget *>("multiDocumentFiles")->isVisible());
    plan.files = QStringList{files.filePath("export.wav")};
    respond([&] { action(*md, "multiDocumentExportAction")->trigger(); }, plan);
    QCOMPARE(read(plan.files.first()), read(files.filePath("audio.wav")));
    action(window, "navigateBackAction")->trigger();
    follow(*md, "Binärdatei verwalten");
    QCOMPARE(md->selectedObjectId(), object(*md, "opaque.bin").id);
    action(*md, "multiDocumentHomeAction")->trigger();
    follow(*md, "Relativer Verweis aus dem Unterordner");
    QCOMPARE(currentView(*md)->displayedObjectId(), appendixId);
    QCOMPARE(md->documentSession().manifest().mainObjectId, mainId);
    action(window, "navigateBackAction")->trigger();
    QCOMPARE(currentView(*md)->displayedObjectId(), mainId);
    action(window, "navigateForwardAction")->trigger();
    QCOMPARE(currentView(*md)->displayedObjectId(), appendixId);

    md->showOverallView();
    window.resize(760, 680);
    QCoreApplication::processEvents();
    auto *toolbar = md->findChild<QToolBar *>("multiDocumentToolbar");
    auto *extension = toolbar->findChild<QToolButton *>("qt_toolbar_ext_button");
    QVERIFY(extension->isVisible());
    bool navigationReachable = false;
    QTimer::singleShot(0, [&] {
        if (auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
            navigationReachable = menu->actions().contains(
                action(*md, "multiDocumentNavigationMenuAction"));
            menu->close();
        }
    });
    QTest::mouseClick(extension, Qt::LeftButton);
    QVERIFY(navigationReachable);
    if (mode == "text")
        QVERIFY(screenshot(window, "narrow"));
    window.resize(1150, 840);
    follow(*md, "Zum Hintergrund");
    auto *content = currentView(*md)->browser();
    content->zoomIn(3);
    content->setTextCursor(content->document()->find("Lesestelle soll"));
    content->verticalScrollBar()->setValue(content->verticalScrollBar()->maximum());
    QCoreApplication::processEvents();
    const auto top = content->cursorForPosition(QPoint(0, 0)).position();
    const auto selection = content->textCursor().selectedText();
    const auto zoom = content->font().pointSizeF();
    const auto expected = snapshot(*md);
    const auto archive = files.filePath("acceptance.zip");
    plan.files = QStringList{archive};
    respond([&] { action(window, "saveAsAction")->trigger(); }, plan);
    QCOMPARE(plan.unexpected, 0);
    QVERIFY(!md->documentSession().isModified());
    const auto archivedBytes = read(archive);
    const auto documentId = md->documentSession().manifest().documentId;
    const auto profile = DisplayStateStore::settingsKey(archive, documentId);
    QVERIFY(QSettings("ToyLisp", "ToyLisp").contains(profile));
    QVERIFY(write("toylisp-multidocument-acceptance-" + mode + ".zip", archivedBytes));
    QPointer<MultiDocumentEditor> closed(md);
    action(window, "closeAction")->trigger();
    QTRY_VERIFY(closed.isNull());
    QCOMPARE(tabs->currentWidget(), plain);
    QVERIFY(plain->toPlainText().contains("ALPHA [M14]"));
    QString error;
    QVERIFY2(window.openDocument(archive, error), qPrintable(error));
    md = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    QVERIFY(md);
    QCOMPARE(snapshot(*md), expected);
    QCOMPARE(read(archive), archivedBytes);
    QVERIFY(!md->documentSession().isModified());
    QVERIFY(!md->documentSession().canUndoFileAction());
    QVERIFY(!md->canNavigateBack());
    QCOMPARE(currentView(*md)->displayedObjectId(), appendixId);
    content = currentView(*md)->browser();
    QCOMPARE(content->font().pointSizeF(), zoom);
    QCOMPARE(content->textCursor().selectedText(), selection);
    QTRY_COMPARE(content->cursorForPosition(QPoint(0, 0)).position(), top);
    QCOMPARE(external.size(), 1);
    QVERIFY(screenshot(window, mode + "-reopened"));
    auto *restoredCss = source(*md, originalCss);
    QCOMPARE(restoredCss->font().pointSizeF(), 15.25);
    QCOMPARE(restoredCss->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    QCOMPARE(restoredCss->textCursor().selectedText(), QStringLiteral(".note"));
    QCOMPARE(restoredCss->document()->availableUndoSteps(), 0);
    QCOMPARE(
        md->documentSession().objectSession(object(*md, "audio.wav").id)->data(),
        read(files.filePath("audio.wav")));
    QCOMPARE(
        md->documentSession().objectSession(object(*md, "opaque.bin").id)->data(),
        read(files.filePath("opaque.bin")));
    QVERIFY(window.close());
}

void MultiDocumentAcceptanceTests::neutralToyLispInterchange_data()
{
    QTest::addColumn<bool>("htmlMain");
    QTest::newRow("text-main") << false;
    QTest::newRow("html-main") << true;
}

void MultiDocumentAcceptanceTests::neutralToyLispInterchange()
{
    QFETCH(bool, htmlMain);
    QTemporaryDir directory;
    const auto path = directory.filePath("shared.zip");
    const auto report = read(QFINDTESTDATA("fixtures/multidocument/verse-python-mw.txt"));
    QVERIFY(!report.isEmpty());
    auto initial = MultiDocument::plainTextTemplate();
    if (htmlMain) {
        initial.mainPath = "main.html";
        initial.objects[0].path = initial.mainPath;
        initial.objects[0].type = ObjectType::Html;
    }
    initial.objects[0].data = "<p>Shared archive</p><include href='parts/report.txt'>"
                              "<img src='image.svg'>";
    initial.objects[1].data = "/* retain user CSS */\n.verse-iast { color: #123456; }";
    initial.objects.append({"parts/report.txt", ObjectType::Text, report});
    initial.objects.append({"opaque.bin", ObjectType::Binary, QByteArray::fromHex("00ff108000")});
    initial.objects.append({"audio.wav", ObjectType::Audio, QByteArray::fromHex("524946460000")});
    initial.objects.append(
        {"image.svg",
         ObjectType::Image,
         "<svg xmlns='http://www.w3.org/2000/svg' width='4' height='3'>"
         "<rect width='4' height='3' fill='red'/></svg>"});
    MultiDocument model;
    QString error;
    QVERIFY2(MultiDocument::create(initial, model, error), qPrintable(error));
    const auto reportId = model.objectAtPath("parts/report.txt")->metadata.id;
    const auto mainId = model.mainObjectId();
    const auto cssId = model.styleSheetObjectId();

    MultiDocumentEditorOptions options;
    options.initialDocument = model;
    MultiDocumentEditor neutral(nullptr, options);
    QVERIFY(neutral.openObject(reportId, error));
    auto *plain = neutral.activeEditor();
    QVERIFY(plain);
    QVERIFY(!qobject_cast<Editor *>(plain));
    plain->moveCursor(QTextCursor::End);
    plain->insertPlainText("\n<p>Neutral edit</p>");
    QVERIFY(neutral.save(path, error));
    const auto beforeView = snapshot(neutral);
    neutral.showOverallView();
    auto *plainView = currentView(neutral);
    QVERIFY2(plainView->prepare(), qPrintable(plainView->errorMessage()));
    QVERIFY(plainView->browser()->toPlainText().contains("==macro"));
    QVERIFY(plainView->browser()->toPlainText().contains("Neutral edit"));
    QVERIFY(!plainView->browser()->document()->find("first sense").currentTable());
    QCOMPARE(snapshot(neutral), beforeView);
    QVERIFY(!neutral.documentSession().isModified());

    MainWindow window(directory.path());
    window.resize(900, 650);
    window.show();
    QVERIFY2(window.openDocument(path, error), qPrintable(error));
    auto *toy = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    QVERIFY(toy);
    QCOMPARE(snapshot(*toy), beforeView);
    toy->showOverallView();
    auto *toyView = currentView(*toy);
    QVERIFY2(toyView->prepare(), qPrintable(toyView->errorMessage()));
    QVERIFY(toyView->browser()->document()->find("first sense").currentTable());
    QVERIFY(!toyView->browser()->toPlainText().contains("==macro"));
    QCOMPARE(snapshot(*toy), beforeView);
    QCOMPARE(window.currentDocumentTab()->activeMacroCount(), 0);
    QCOMPARE(window.currentDocumentTab()->activeEvaluationCount(), 0);
    auto *specialized = source(*toy, reportId);
    QVERIFY(specialized);
    appendText(*specialized, "\n<p>ToyLisp edit</p>");
    QVERIFY(toy->save(path, error));
    const auto shared = snapshot(*toy);
    QVERIFY(window.close());

    MultiDocumentEditor reopened;
    QVERIFY(reopened.load(path, error));
    QCOMPARE(snapshot(reopened), shared);
    QCOMPARE(reopened.documentSession().manifest().mainObjectId, mainId);
    QCOMPARE(reopened.documentSession().manifest().styleSheetObjectId, cssId);
    QVERIFY(reopened.openObject(reportId, error));
    auto *restored = reopened.activeEditor();
    QVERIFY(!qobject_cast<Editor *>(restored));
    QCOMPARE(restored->document()->availableUndoSteps(), 0);
    QVERIFY(restored->toPlainText().contains("ToyLisp edit"));
    auto cursor = restored->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(" extra");
    QVERIFY(reopened.documentSession().isModified());
    restored->undo();
    QVERIFY(!reopened.documentSession().isModified());
    QVERIFY(reopened.documentSession().renameObject(reportId, "parts/renamed.txt", error));
    QVERIFY(reopened.documentSession().undoFileAction(error));
    QVERIFY(reopened.openObject(reportId, error));
    QCOMPARE(reopened.activeEditor(), restored);
    QCOMPARE(snapshot(reopened), shared);
    QVERIFY(!reopened.documentSession().isModified());

    MultiDocument roundtrip;
    QVERIFY(reopened.documentSession().snapshot(roundtrip, error));
    for (const auto &entry : model.objects()) {
        const auto *actual = roundtrip.object(entry.metadata.id);
        QVERIFY(actual);
        QCOMPARE(actual->metadata.path, entry.metadata.path);
        QCOMPARE(actual->metadata.type, entry.metadata.type);
        if (entry.metadata.id != reportId)
            QCOMPARE(actual->data, entry.data);
    }
    QVERIFY(reopened.save(path, error));
}

QTEST_MAIN(MultiDocumentAcceptanceTests)
