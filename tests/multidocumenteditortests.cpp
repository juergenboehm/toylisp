#include "multidocumenteditortests.h"

#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/multidocumenttab.h"
#include <QAction>
#include <QBuffer>
#include <QComboBox>
#include <QDataStream>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextDocumentLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QWheelEvent>

using namespace multidocument;

EvaluationJob *ObjectDelayedEvaluator::startEvaluation(const QString &, QObject *parent)
{
    auto *job = new EvaluationJob(parent);
    jobs.append(job);
    QObject::connect(job, &EvaluationJob::cancellationRequested, job, [this] { ++cancelled; });
    return job;
}

QAction *MultiDocumentEditorTests::action(QObject &owner, const char *name)
{
    auto *result = owner.findChild<QAction *>(name);
    if (!result)
        qFatal("Missing action: %s", name);
    return result;
}

QTabWidget *MultiDocumentEditorTests::tabs(MainWindow &window)
{
    return window.findChild<QTabWidget *>("documentTabs");
}

MultiDocumentEditor *MultiDocumentEditorTests::newDocument(MainWindow &window)
{
    action(window, "newMultiDocumentAction")->trigger();
    auto *result = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!result)
        qFatal("Missing MultiDocument");
    return result;
}

QByteArray MultiDocumentEditorTests::snapshot(MultiDocumentEditor &editor)
{
    MultiDocument model;
    QByteArray json;
    QString error;
    if (!editor.documentSession().snapshot(model, error) || !model.manifest().toJson(json, error))
        qFatal("Invalid test snapshot");
    QByteArray result;
    QDataStream stream(&result, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : model.objects()) {
        stream << quint32(object.data.size());
        stream.writeRawData(object.data.constData(), object.data.size());
    }
    return result;
}

bool MultiDocumentEditorTests::writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QByteArray MultiDocumentEditorTests::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Could not read test file");
    return file.readAll();
}

QByteArray MultiDocumentEditorTests::png(const QColor &color)
{
    QImage image(96, 64, QImage::Format_ARGB32);
    image.fill(color);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("PNG plugin unavailable");
    return bytes;
}

void MultiDocumentEditorTests::insert(Editor &editor, const QString &text)
{
    auto cursor = editor.textCursor();
    cursor.beginEditBlock();
    cursor.insertText(text);
    cursor.endEditBlock();
    editor.setTextCursor(cursor);
}

void MultiDocumentEditorTests::replaceText(Editor &editor, const QString &text)
{
    editor.selectAll();
    insert(editor, text);
}

void MultiDocumentEditorTests::evaluate(Editor &editor, const QString &marker)
{
    auto cursor = editor.document()->find(marker);
    if (cursor.isNull())
        qFatal("Missing evaluation marker");
    cursor.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(cursor);
    QTest::keyClick(&editor, Qt::Key_Return);
}

void MultiDocumentEditorTests::respond(const std::function<void()> &operation, ObjectDialogPlan &plan)
{
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *modal = QApplication::activeModalWidget();
        if (!modal)
            return;
        if (auto *file = qobject_cast<QFileDialog *>(modal)) {
            ++plan.fileDialogs;
            file->setOption(QFileDialog::DontConfirmOverwrite);
            if (plan.cancelFile || plan.files.isEmpty()) {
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
            if (plan.cancelInput)
                input->reject();
            else {
                input->setTextValue(plan.input);
                input->accept();
            }
        } else if (modal->objectName() == "multiDocumentNewFileDialog") {
            if (plan.cancelNew)
                qobject_cast<QDialog *>(modal)->reject();
            else {
                modal->findChild<QLineEdit *>("newObjectPath")->setText(plan.newPath);
                auto *type = modal->findChild<QComboBox *>("newObjectType");
                type->setCurrentIndex(type->findData(int(plan.newType)));
                QMetaObject::invokeMethod(modal, "accept", Qt::DirectConnection);
            }
        } else if (auto *message = qobject_cast<QMessageBox *>(modal)) {
            if (message->objectName() == "multiDocumentConflictDialog") {
                ++plan.conflicts;
                const QString text = plan.conflict == ConflictAction::Replace ? "Replace"
                                     : plan.conflict == ConflictAction::Rename
                                         ? "Choose another name…"
                                         : "Cancel";
                for (auto *button : message->buttons()) {
                    if (button->text() == text) {
                        button->click();
                        return;
                    }
                }
                message->reject();
            } else if (message->standardButtons().testFlag(QMessageBox::Save))
                message->button(plan.closeAnswer)->click();
            else {
                ++plan.warnings;
                message->button(QMessageBox::Ok)->click();
            }
        } else
            qobject_cast<QDialog *>(modal)->reject();
    });
    driver.start(1);
    operation();
    driver.stop();
}

QString MultiDocumentEditorTests::addObject(
    MultiDocumentEditor &editor, const QString &path, ObjectType type, const QByteArray &data)
{
    QStringList ids;
    QString error;
    if (!editor.documentSession().importObjects({{path, type, data}}, ids, error))
        qFatal("Could not add test object: %s", qPrintable(error));
    return ids.first();
}

Editor *MultiDocumentEditorTests::openText(MultiDocumentEditor &editor, const QString &id)
{
    QString error;
    if (!editor.openObject(id, error) || !editor.activeEditor())
        qFatal("Could not open test text: %s", qPrintable(error));
    return qobject_cast<Editor *>(editor.activeEditor());
}

QString MultiDocumentEditorTests::writeMacro(const QString &directory)
{
    const auto path = directory + "/a.py";
    if (!writeFile(
            path,
            "import builtins, time\nfrom pathlib import Path\n"
            "def macro(txt):\n"
            "    builtins.m06_count = getattr(builtins, 'm06_count', 0) + 1\n"
            "    if txt.startswith('hold'):\n"
            "        Path(__file__).with_suffix('.started').touch()\n"
            "        time.sleep(0.5)\n"
            "    return txt.upper() + ':' + str(builtins.m06_count)\n"))
        qFatal("Could not write test macro");
    return path;
}

void MultiDocumentEditorTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
    python = QStandardPaths::findExecutable("python3");
}

void MultiDocumentEditorTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentEditorTests::attachmentPreservesDocument()
{
    EvaluatorRegistry registry;
    auto widget = std::make_unique<MultiDocumentEditor>(
        nullptr, toylisp::multiDocumentEditorOptions(registry));
    auto source = widget->documentSession().objectSession(
        widget->documentSession().manifest().mainObjectId);
    QString error;
    auto *document = source->textDocument(error);
    QTextCursor cursor(document);
    cursor.insertText("before binding");
    const auto undoSteps = document->availableUndoSteps();
    const auto before = snapshot(*widget);
    auto *editor = openText(*widget, widget->documentSession().manifest().mainObjectId);
    QCOMPARE(editor->document(), document);
    QVERIFY(qobject_cast<QPlainTextDocumentLayout *>(document->documentLayout()));
    QCOMPARE(editor->toPlainText(), QStringLiteral("before binding"));
    QCOMPARE(document->availableUndoSteps(), undoSteps);
    QCOMPARE(snapshot(*widget), before);
    QVERIFY(!editor->load("unused", error));
    QVERIFY(!editor->save("unused", error));
    QPointer<Editor> released(editor);
    widget.reset();
    QVERIFY(released.isNull());
    QCOMPARE(source->data(), QByteArray("before binding"));
    QVERIFY(!source->isActive());
    document->undo();
    QVERIFY(source->data().isEmpty());
}

void MultiDocumentEditorTests::switchingAndGlobalActions()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto manifest = md->documentSession().manifest();
    auto *main = openText(*md, manifest.mainObjectId);
    insert(*main, QString(200, 'x') + "\nsecond");
    auto cursor = main->textCursor();
    cursor.setPosition(2);
    cursor.setPosition(8, QTextCursor::KeepAnchor);
    main->setTextCursor(cursor);
    action(window, "lineWrapAction")->trigger();
    const auto position = main->viewport()->rect().center();
    QWheelEvent wheel(
        position,
        main->viewport()->mapToGlobal(position),
        {},
        QPoint(0, 120),
        Qt::NoButton,
        Qt::ControlModifier,
        Qt::NoScrollPhase,
        false);
    QApplication::sendEvent(main->viewport(), &wheel);
    const auto size = main->font().pointSizeF();
    auto *css = openText(*md, manifest.styleSheetObjectId);
    const auto cssBefore = css->toPlainText();
    QVERIFY(!action(window, "lineWrapAction")->isChecked());
    QCOMPARE(openText(*md, manifest.mainObjectId), main);
    QCOMPARE(main->textCursor().selectedText(), QString(6, 'x'));
    QCOMPARE(main->font().pointSizeF(), size);
    QVERIFY(action(window, "lineWrapAction")->isChecked());
    action(window, "cutAction")->trigger();
    QCOMPARE(css->toPlainText(), cssBefore);
    action(window, "undoAction")->trigger();
    QCOMPARE(main->toPlainText(), QString(200, 'x') + "\nsecond");
    md->showFiles();
    QVERIFY(!window.currentDocumentTab()->activeEditor());
    QVERIFY(!action(window, "runMacroAction")->isEnabled());
    QVERIFY(!action(window, "undoAction")->isEnabled());
    QCOMPARE(openText(*md, manifest.mainObjectId), main);
    action(window, "normalSizeAction")->trigger();
    QCOMPARE(main->font().pointSizeF(), 12.0);
    QCOMPARE(css->font().pointSizeF(), 12.0);
}

void MultiDocumentEditorTests::createAndUndo_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("text") << int(ObjectType::Text);
    QTest::newRow("html-source") << int(ObjectType::Html);
    QTest::newRow("css-source") << int(ObjectType::Css);
}

void MultiDocumentEditorTests::scrollAndFileUndo()
{
    MainWindow window;
    window.resize(1100, 700);
    window.show();
    auto *md = newDocument(window);
    const auto manifest = md->documentSession().manifest();
    auto *editor = openText(*md, manifest.mainObjectId);
    insert(*editor, QString("long text ").repeated(70) + QString("\nnext line").repeated(200));
    auto cursor = editor->textCursor();
    cursor.setPosition(15);
    cursor.setPosition(23, QTextCursor::KeepAnchor);
    editor->setTextCursor(cursor);
    QCoreApplication::processEvents();
    editor->verticalScrollBar()->setValue(47);
    editor->horizontalScrollBar()->setValue(90);
    const auto vertical = editor->verticalScrollBar()->value();
    const auto horizontal = editor->horizontalScrollBar()->value();
    QVERIFY(vertical > 0);
    QVERIFY(horizontal > 0);
    openText(*md, manifest.styleSheetObjectId);
    QCOMPARE(openText(*md, manifest.mainObjectId), editor);
    QCOMPARE(editor->verticalScrollBar()->value(), vertical);
    QCOMPARE(editor->horizontalScrollBar()->value(), horizontal);
    action(*md, "multiDocumentDeleteAction")->trigger();
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(md->activeEditor(), editor);
    QCOMPARE(editor->textCursor().selectionStart(), 15);
    QCOMPARE(editor->textCursor().selectionEnd(), 23);
    QCOMPARE(editor->verticalScrollBar()->value(), vertical);
    QCOMPARE(editor->horizontalScrollBar()->value(), horizontal);
    QVERIFY(editor->document()->isUndoAvailable());
    md->showFiles();
    auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
    QString error;
    QTemporaryDir directory;
    QVERIFY(md->save(directory.filePath("scroll-test.zip"), error));
    auto *row = files->topLevelItem(0);
    QVERIFY(row->text(4).isEmpty());
    openText(*md, manifest.mainObjectId);
    insert(*editor, "changed");
    QCOMPARE(files->topLevelItem(0), row);
    QCOMPARE(row->text(4), QStringLiteral("*"));
}

void MultiDocumentEditorTests::cancelledDialogs_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::newRow("new") << QByteArray("multiDocumentNewFileAction");
    QTest::newRow("import") << QByteArray("multiDocumentImportAction");
    QTest::newRow("export") << QByteArray("multiDocumentExportAction");
    QTest::newRow("rename") << QByteArray("multiDocumentRenameAction");
    QTest::newRow("replace") << QByteArray("multiDocumentReplaceAction");
}

void MultiDocumentEditorTests::cancelledDialogs()
{
    QFETCH(QByteArray, name);
    MainWindow window;
    auto *md = newDocument(window);
    auto *editor = openText(*md, md->documentSession().manifest().mainObjectId);
    insert(*editor, "draft");
    const auto before = snapshot(*md);
    ObjectDialogPlan plan;
    plan.cancelFile = plan.cancelInput = plan.cancelNew = true;
    respond([&] { action(*md, name.constData())->trigger(); }, plan);
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(md->activeEditor(), editor);
    QCOMPARE(editor->toPlainText(), QStringLiteral("draft"));
    QVERIFY(editor->document()->isUndoAvailable());
    QVERIFY(!md->documentSession().canUndoFileAction());
    QCOMPARE(plan.warnings, 0);
}

void MultiDocumentEditorTests::invalidActionReportsPath()
{
    MainWindow window;
    auto *md = newDocument(window);
    const auto id = addObject(*md, "broken.txt", ObjectType::Text, QByteArray("\xff", 1));
    auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
    for (int i = 0; i < files->topLevelItemCount(); ++i) {
        if (files->topLevelItem(i)->data(0, Qt::UserRole).toString() == id)
            files->setCurrentItem(files->topLevelItem(i));
    }
    const auto before = snapshot(*md);
    ObjectDialogPlan plan;
    respond([&] { action(*md, "multiDocumentOpenObjectAction")->trigger(); }, plan);
    QCOMPARE(plan.warnings, 1);
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains("broken.txt"));
    QCOMPARE(snapshot(*md), before);
}

void MultiDocumentEditorTests::createAndUndo()
{
    QFETCH(int, type);
    MainWindow window;
    auto *md = newDocument(window);
    ObjectDialogPlan plan;
    plan.newPath = "parts/new.txt";
    plan.newType = ObjectType(type);
    respond([&] { action(*md, "multiDocumentNewFileAction")->trigger(); }, plan);
    QCOMPARE(plan.warnings, 0);
    const auto id = md->selectedObjectId();
    auto *editor = qobject_cast<Editor *>(md->activeEditor());
    QVERIFY(editor);
    insert(*editor, "<h1>source</h1>");
    const auto fileStep = md->documentSession().undoFileActionText();
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QVERIFY(editor->toPlainText().isEmpty());
    QCOMPARE(md->documentSession().undoFileActionText(), fileStep);
    editor->redo();
    QPointer<Editor> retained(editor);
    auto *undo = action(*md, "multiDocumentUndoFileAction");
    auto *redo = action(*md, "multiDocumentRedoFileAction");
    QVERIFY(undo->shortcuts().isEmpty());
    QVERIFY(redo->shortcuts().isEmpty());
    QVERIFY(undo->toolTip().contains(plan.newPath));
    undo->trigger();
    QVERIFY(!md->documentSession().objectSession(id));
    QVERIFY(retained);
    QVERIFY(!md->activeEditor());
    QTest::keyClick(
        md->findChild<QTreeWidget *>("multiDocumentFiles"), Qt::Key_Z, Qt::ControlModifier);
    QVERIFY(!md->documentSession().objectSession(id));
    redo->trigger();
    QCOMPARE(md->activeEditor(), retained.data());
    QCOMPARE(editor->toPlainText(), QStringLiteral("<h1>source</h1>"));
    QVERIFY(editor->document()->isUndoAvailable());
}

void MultiDocumentEditorTests::importConflict_data()
{
    QTest::addColumn<int>("choice");
    QTest::newRow("cancel") << int(ConflictAction::Cancel);
    QTest::newRow("rename") << int(ConflictAction::Rename);
    QTest::newRow("replace") << int(ConflictAction::Replace);
}

void MultiDocumentEditorTests::importConflict()
{
    QFETCH(int, choice);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto first = directory.filePath("first.txt");
    const auto duplicate = directory.filePath("main.txt");
    QVERIFY(writeFile(first, "first imported"));
    QVERIFY(writeFile(duplicate, "replacement"));
    MainWindow window;
    auto *md = newDocument(window);
    const auto mainId = md->documentSession().manifest().mainObjectId;
    auto *original = openText(*md, mainId);
    insert(*original, "unsaved old version");
    const auto before = snapshot(*md);
    ObjectDialogPlan plan;
    plan.files = QStringList{first, duplicate};
    plan.conflict = ConflictAction(choice);
    plan.input = "copies/main.txt";
    respond([&] { action(*md, "multiDocumentImportAction")->trigger(); }, plan);
    QCOMPARE(plan.conflicts, 1);
    QCOMPARE(plan.warnings, 0);
    if (plan.conflict == ConflictAction::Cancel) {
        QCOMPARE(snapshot(*md), before);
        return;
    }
    QCOMPARE(
        md->documentSession().manifest().objects.size(),
        plan.conflict == ConflictAction::Replace ? 3 : 4);
    QVERIFY(writeFile(first, "changed externally"));
    MultiDocument model;
    QString error;
    QVERIFY(md->documentSession().snapshot(model, error));
    QCOMPARE(model.objectAtPath("first.txt")->data, QByteArray("first imported"));
    if (plan.conflict == ConflictAction::Replace) {
        QVERIFY(openText(*md, mainId) != original);
        QCOMPARE(md->activeEditor()->toPlainText(), QStringLiteral("replacement"));
    }
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(openText(*md, mainId), original);
    QCOMPARE(original->toPlainText(), QStringLiteral("unsaved old version"));
    QVERIFY(original->document()->isUndoAvailable());
}

void MultiDocumentEditorTests::renameAndRoles()
{
    MainWindow window;
    auto *md = newDocument(window);
    const auto html = addObject(*md, "part.html", ObjectType::Html, "<p>source</p>");
    const auto css = addObject(*md, "extra.css", ObjectType::Css, "p { color: red; }");
    auto *editor = openText(*md, html);
    ObjectDialogPlan plan;
    plan.input = "chapters/renamed.html";
    respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
    QCOMPARE(md->activeEditor(), editor);
    QVERIFY(editor->textCursor().document() == editor->document());
    action(*md, "multiDocumentSetMainAction")->trigger();
    QCOMPARE(md->documentSession().manifest().mainObjectId, html);
    openText(*md, css);
    action(*md, "multiDocumentSetStyleAction")->trigger();
    QCOMPARE(md->documentSession().manifest().styleSheetObjectId, css);
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QVERIFY(md->documentSession().manifest().styleSheetObjectId != css);
    action(*md, "multiDocumentRedoFileAction")->trigger();
    QCOMPARE(md->documentSession().manifest().styleSheetObjectId, css);
    openText(*md, html);
    action(*md, "multiDocumentDeleteAction")->trigger();
    QVERIFY(md->documentSession().manifest().mainObjectId.isEmpty());
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(md->documentSession().manifest().mainObjectId, html);
    QCOMPARE(md->activeEditor(), editor);
}

void MultiDocumentEditorTests::exportAndPreservation()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MainWindow window;
    auto *md = newDocument(window);
    QString error;
    const auto archive = directory.filePath("source.zip");
    QVERIFY(window.currentDocumentTab()->save(archive, error));
    const auto main = md->documentSession().manifest().mainObjectId;
    auto *editor = openText(*md, main);
    insert(*editor, "current draft\n");
    const auto before = snapshot(*md);
    ObjectDialogPlan plan;
    plan.files = QStringList{directory.filePath("export.txt")};
    respond([&] { action(*md, "multiDocumentExportAction")->trigger(); }, plan);
    QCOMPARE(plan.warnings, 0);
    QCOMPARE(readFile(plan.files.first()), QByteArray("current draft\n"));
    QVERIFY(md->documentSession().isModified());
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(md->documentSession().filePath(), archive);
    QVERIFY(editor->document()->isUndoAvailable());
    action(window, "saveAction")->trigger();
    QVERIFY(!md->documentSession().isModified());
    QVERIFY(editor->document()->isUndoAvailable());
    editor->undo();
    QVERIFY(md->documentSession().isModified());
    editor->redo();
    QVERIFY(!md->documentSession().isModified());
}

void MultiDocumentEditorTests::imageReplacementAndAudio()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MainWindow window;
    auto *md = newDocument(window);
    const auto red = png(Qt::red);
    const auto blue = png(Qt::blue);
    const auto id = addObject(*md, "picture.png", ObjectType::Image, red);
    const auto audio = addObject(*md, "sound.wav", ObjectType::Audio, QByteArray("RIFF\0audio", 10));
    const auto binary = addObject(*md, "unknown.bin", ObjectType::Binary, QByteArray("\0\xff", 2));
    QString error;
    QVERIFY(md->openObject(id, error));
    QVERIFY(!md->activeEditor());
    auto *first = md->findChild<QLabel *>("multiDocumentImage");
    QVERIFY(first);
    QCOMPARE(first->pixmap(Qt::ReturnByValue).toImage().pixelColor(0, 0), QColor(Qt::red));
    const auto replacement = directory.filePath("new.png");
    QVERIFY(writeFile(replacement, blue));
    ObjectDialogPlan plan;
    plan.files = QStringList{replacement};
    respond([&] { action(*md, "multiDocumentReplaceAction")->trigger(); }, plan);
    QCOMPARE(md->documentSession().objectSession(id)->data(), blue);
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(md->documentSession().objectSession(id)->data(), red);
    QVERIFY(first->isVisibleTo(md));
    QVERIFY(md->openObject(audio, error));
    QVERIFY(!md->activeEditor());
    QCOMPARE(md->documentSession().objectSession(audio)->data(), QByteArray("RIFF\0audio", 10));
    plan.input = "renamed.wav";
    respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
    auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
    QVERIFY(files->isVisibleTo(md));
    QCOMPARE(files->currentItem()->text(0), QStringLiteral("renamed.wav"));
    QVERIFY(md->openObject(binary, error));
    QVERIFY(!md->activeEditor());
    plan.files = QStringList{directory.filePath("binary-export")};
    respond([&] { action(*md, "multiDocumentExportAction")->trigger(); }, plan);
    QCOMPARE(readFile(plan.files.first()), QByteArray("\0\xff", 2));
}

void MultiDocumentEditorTests::invalidSource_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("invalid-utf8") << int(ObjectType::Text);
    QTest::newRow("invalid-image") << int(ObjectType::Image);
}

void MultiDocumentEditorTests::invalidSource()
{
    QFETCH(int, type);
    MainWindow window;
    auto *md = newDocument(window);
    const auto id = addObject(*md, "bad", ObjectType(type), QByteArray("\xff", 1));
    const auto before = snapshot(*md);
    QString error;
    QVERIFY(!md->openObject(id, error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!md->activeEditor());
    QCOMPARE(md->selectedObjectId(), id);
    QCOMPARE(snapshot(*md), before);
}

void MultiDocumentEditorTests::evaluationLifecycle_data()
{
    QTest::addColumn<QString>("operation");
    QTest::newRow("delete") << "delete";
    QTest::newRow("replace") << "replace";
    QTest::newRow("rename") << "rename";
}

void MultiDocumentEditorTests::evaluationLifecycle()
{
    QFETCH(QString, operation);
    EvaluatorRegistry registry;
    auto delayed = std::make_unique<ObjectDelayedEvaluator>();
    auto *provider = delayed.get();
    registry.addEvaluator("delayed", std::move(delayed));
    MainWindow window;
    auto *md = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry));
    window.addDocumentTab(new MultiDocumentTab(*md, "Test"));
    const auto id = md->documentSession().manifest().mainObjectId;
    auto source = md->documentSession().objectSession(id);
    auto *editor = openText(*md, id);
    insert(*editor, ">>\ninput\n==delayed\nold\n##");
    evaluate(*editor, "==delayed");
    QCOMPARE(provider->jobs.size(), 1);
    auto job = provider->jobs.last();
    const auto token = source->generation();
    const auto before = editor->toPlainText();
    auto cursor = editor->textCursor();
    cursor.setPosition(1);
    editor->setTextCursor(cursor);
    QTemporaryDir directory;
    ObjectDialogPlan plan;
    if (operation == "rename") {
        plan.input = "renamed.txt";
        respond([&] { action(*md, "multiDocumentRenameAction")->trigger(); }, plan);
        QVERIFY(source->acceptsResult(token));
        QVERIFY(!job->isCancelled());
        md->showFiles();
        job->finish({true, "late result"});
        QVERIFY(editor->toPlainText().contains("late result"));
        QCOMPARE(editor->textCursor().position(), 1);
        QVERIFY(!md->activeEditor());
        QCOMPARE(provider->cancelled, 0);
        return;
    }
    if (operation == "delete") {
        action(*md, "multiDocumentDeleteAction")->trigger();
    } else {
        const auto path = directory.filePath("replacement.txt");
        QVERIFY(writeFile(path, "replacement"));
        plan.files = QStringList{path};
        respond([&] { action(*md, "multiDocumentReplaceAction")->trigger(); }, plan);
        QVERIFY(md->activeEditor() != editor);
        QCOMPARE(md->activeEditor()->toPlainText(), QStringLiteral("replacement"));
    }
    QCOMPARE(provider->cancelled, 1);
    QVERIFY(!source->acceptsResult(token));
    QVERIFY(editor->isReadOnly());
    QCOMPARE(editor->activeEvaluationCount(), 0);
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QCOMPARE(openText(*md, id), editor);
    QVERIFY(!editor->isReadOnly());
    QVERIFY(!source->acceptsResult(token));
    if (job)
        job->finish({true, "stale result"});
    QCOMPARE(editor->toPlainText(), before);
    QCOMPARE(editor->textCursor().position(), 1);
    QVERIFY(editor->document()->isUndoAvailable());
    evaluate(*editor, "==delayed");
    QCOMPARE(provider->jobs.size(), 2);
    provider->jobs.last()->finish({true, "fresh result"});
    QVERIFY(editor->toPlainText().contains("fresh result"));
}

void MultiDocumentEditorTests::sharedArithmeticEnvironment()
{
    MainWindow window;
    auto *plain = window.currentDocumentTab()->activeEditor();
    insert(*plain, ">>\nm06value = 17\n==arith");
    evaluate(*plain, "==arith");
    auto *md = newDocument(window);
    auto *editor = openText(*md, md->documentSession().manifest().mainObjectId);
    insert(*editor, ">>\nm06value + 4\n==arith");
    evaluate(*editor, "==arith");
    QVERIFY2(editor->toPlainText().contains("\n21\n##"), qPrintable(editor->toPlainText()));
    const auto html = addObject(*md, "fragment.html", ObjectType::Html, ">>\nm06value + 5\n==");
    auto *other = openText(*md, html);
    evaluate(*other, "==");
    QVERIFY(other->toPlainText().contains("\n22\n##"));
}

void MultiDocumentEditorTests::sharedMacroService()
{
    if (python.isEmpty())
        QSKIP("Python 3 is unavailable");
    QTemporaryDir directory;
    writeMacro(directory.path());
    QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    MainWindow window(directory.path());
    auto *plain = window.currentDocumentTab()->activeEditor();
    insert(*plain, "seed");
    plain->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_COMPARE(plain->toPlainText(), QStringLiteral("SEED:1"));
    auto *md = newDocument(window);
    const auto manifest = md->documentSession().manifest();
    auto *main = openText(*md, manifest.mainObjectId);
    insert(*main, "hold");
    main->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_VERIFY(QFile::exists(directory.filePath("a.started")));
    auto *css = openText(*md, manifest.styleSheetObjectId);
    replaceText(*css, "next");
    css->selectAll();
    action(window, "runMacroAction")->trigger();
    QCOMPARE(window.findChild<QLabel *>("macroStatus")->text(), QStringLiteral("Pending macros: 2"));
    tabs(window)->setCurrentIndex(0);
    const auto cursor = plain->textCursor();
    QTRY_COMPARE(main->toPlainText(), QStringLiteral("HOLD:2"));
    QTRY_COMPARE(css->toPlainText(), QStringLiteral("NEXT:3"));
    QCOMPARE(window.currentDocumentTab()->activeEditor(), plain);
    QCOMPARE(plain->textCursor().position(), cursor.position());
    tabs(window)->setCurrentWidget(md);
    openText(*md, manifest.mainObjectId);
    replaceText(*main, ">>\nblock\n==macro");
    evaluate(*main, "==macro");
    QTRY_VERIFY(main->toPlainText().contains("BLOCK:4"));
    main->undo();
    QVERIFY(!main->toPlainText().contains("BLOCK:4"));
}

void MultiDocumentEditorTests::macroInvalidation_data()
{
    QTest::addColumn<QString>("operation");
    QTest::newRow("delete") << "delete";
    QTest::newRow("replace") << "replace";
    QTest::newRow("restart") << "restart";
    QTest::newRow("interpreter-change") << "interpreter";
}

void MultiDocumentEditorTests::macroInvalidation()
{
    QFETCH(QString, operation);
    if (python.isEmpty())
        QSKIP("Python 3 is unavailable");
    QTemporaryDir directory;
    writeMacro(directory.path());
    QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    MainWindow window(directory.path());
    auto *md = newDocument(window);
    const auto id = md->documentSession().manifest().mainObjectId;
    auto source = md->documentSession().objectSession(id);
    auto *editor = openText(*md, id);
    insert(*editor, "hold");
    editor->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_VERIFY(QFile::exists(directory.filePath("a.started")));
    const auto token = source->generation();
    ObjectDialogPlan plan;
    const bool structural = operation == "delete" || operation == "replace";
    if (operation == "delete") {
        action(*md, "multiDocumentDeleteAction")->trigger();
    } else if (operation == "replace") {
        plan.files = QStringList{directory.filePath("replacement.txt")};
        QVERIFY(writeFile(plan.files.first(), "replacement"));
        respond([&] { action(*md, "multiDocumentReplaceAction")->trigger(); }, plan);
    } else {
        md->showFiles();
        action(window, "newTextAction")->trigger();
        auto *queued = window.currentDocumentTab()->activeEditor();
        insert(*queued, "queued");
        queued->selectAll();
        action(window, "runMacroAction")->trigger();
        if (operation == "restart")
            action(window, "restartMacroInterpreterAction")->trigger();
        else
            respond([&] { action(window, "pythonInterpreterAction")->trigger(); }, plan);
        QVERIFY(!queued->macroIsRunning());
        QCOMPARE(queued->toPlainText(), QStringLiteral("queued"));
        tabs(window)->setCurrentWidget(md);
        QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    }
    QVERIFY(!editor->macroIsRunning());
    QCOMPARE(editor->toPlainText(), QStringLiteral("hold"));
    if (structural) {
        QVERIFY(!source->acceptsResult(token));
        action(*md, "multiDocumentUndoFileAction")->trigger();
        QCOMPARE(openText(*md, id), editor);
        QVERIFY(!source->acceptsResult(token));
    } else {
        QCOMPARE(openText(*md, id), editor);
    }
    replaceText(*editor, "quick");
    editor->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_COMPARE(
        editor->toPlainText(), structural ? QStringLiteral("QUICK:2") : QStringLiteral("QUICK:1"));
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("quick"));
}

void MultiDocumentEditorTests::cancelBeforeClose()
{
    if (python.isEmpty())
        QSKIP("Python 3 is unavailable");
    QTemporaryDir directory;
    writeMacro(directory.path());
    QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    MainWindow window(directory.path());
    auto *md = newDocument(window);
    auto *editor = openText(*md, md->documentSession().manifest().mainObjectId);
    insert(*editor, "hold");
    editor->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_VERIFY(QFile::exists(directory.filePath("a.started")));
    md->showFiles();
    bool prompted = false;
    bool cancelledBeforePrompt = false;
    QTimer::singleShot(0, [&] {
        auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (message) {
            prompted = true;
            cancelledBeforePrompt = !editor->macroIsRunning();
            message->button(QMessageBox::Cancel)->click();
        }
    });
    action(window, "closeAction")->trigger();
    QVERIFY(prompted);
    QVERIFY(cancelledBeforePrompt);
    QCOMPARE(window.currentDocumentTab()->widget(), md);
    QCOMPARE(editor->toPlainText(), QStringLiteral("hold"));
    QVERIFY(!md->activeEditor());
}

void MultiDocumentEditorTests::fileBranchReleasesViews()
{
    MainWindow window;
    auto *md = newDocument(window);
    auto id = addObject(*md, "temporary.txt", ObjectType::Text, "temporary");
    QPointer<Editor> editor(openText(*md, id));
    action(*md, "multiDocumentUndoFileAction")->trigger();
    QVERIFY(editor);
    QVERIFY(editor->isReadOnly());
    QVERIFY(md->documentSession().canRedoFileAction());
    addObject(*md, "branch.txt", ObjectType::Text, "branch");
    QVERIFY(editor.isNull());
    QVERIFY(!md->documentSession().canRedoFileAction());
}

void MultiDocumentEditorTests::contextMenuAndScreenshots()
{
    MainWindow window;
    window.resize(1250, 850);
    window.show();
    auto *md = newDocument(window);
    auto *editor = openText(*md, md->documentSession().manifest().mainObjectId);
    insert(*editor, "MultiDocument — Quelltext\n\n>>\n2 + 3\n==arith");
    evaluate(*editor, "==arith");
    addObject(*md, "diagram.png", ObjectType::Image, png(Qt::darkGreen));
    addObject(*md, "audio.wav", ObjectType::Audio, "RIFF");
    openText(*md, md->documentSession().manifest().mainObjectId);
    QCoreApplication::processEvents();
    QVERIFY(window.grab().save("toylisp-multidocument-editor-screenshot.png"));
    md->showFiles();
    auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
    QVERIFY(files);
    QVERIFY(!files->topLevelItem(0)->icon(0).isNull());
    QCOMPARE(files->topLevelItem(0)->text(4), QStringLiteral("*"));
    bool sameActions = false;
    QTimer::singleShot(0, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (menu) {
            sameActions = menu->actions().contains(action(*md, "multiDocumentRenameAction"))
                          && menu->actions().contains(action(*md, "multiDocumentUndoFileAction"))
                          && menu->actions().contains(action(*md, "multiDocumentReplaceAction"));
            menu->close();
        }
    });
    const auto point = files->visualItemRect(files->topLevelItem(0)).center();
    QVERIFY(QMetaObject::invokeMethod(files, "customContextMenuRequested", Q_ARG(QPoint, point)));
    QVERIFY(sameActions);
    QVERIFY(window.grab().save("toylisp-multidocument-files-screenshot.png"));
    window.resize(760, 680);
    QCoreApplication::processEvents();
    auto *toolbar = md->findChild<QToolBar *>("multiDocumentToolbar");
    auto *extension = toolbar->findChild<QToolButton *>("qt_toolbar_ext_button");
    QVERIFY(extension);
    QVERIFY(extension->isVisible());
    bool reachable = false;
    QTimer::singleShot(0, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (menu) {
            reachable = menu->actions().contains(action(*md, "multiDocumentRedoFileAction"));
            menu->close();
        }
    });
    QTest::mouseClick(extension, Qt::LeftButton);
    QVERIFY(reachable);
    QVERIFY(window.grab().save("toylisp-multidocument-editor-narrow-screenshot.png"));
    QVERIFY(action(*md, "multiDocumentOverallViewAction")->isEnabled());
}

void MultiDocumentEditorTests::plainFactoryAndFileHistory()
{
    MultiDocumentEditor editor;
    auto &session = editor.documentSession();
    const auto id = session.manifest().mainObjectId;
    QString error;
    const auto original = session.objectSession(id);
    auto *document = original->textDocument(error);
    QTextCursor(document).insertText("prior text");
    const auto revision = session.revision();
    const auto undo = document->availableUndoSteps();
    QSignalSpy created(&editor, &MultiDocumentEditor::editorCreated);
    QVERIFY(editor.openObject(id, error));
    auto *source = editor.activeEditor();
    QVERIFY(source);
    QVERIFY(!qobject_cast<Editor *>(source));
    QCOMPARE(source->document(), document);
    QCOMPARE(document->availableUndoSteps(), undo);
    QCOMPARE(session.revision(), revision);
    QCOMPARE(created.count(), 1);
    source->undo();
    QVERIFY(source->toPlainText().isEmpty());
    source->redo();
    QCOMPARE(source->toPlainText(), QStringLiteral("prior text"));
    editor.activeEditorAdapter()->setTextPointSize(17.25);
    source->setLineWrapMode(QPlainTextEdit::NoWrap);
    auto cursor = source->textCursor();
    cursor.setPosition(2);
    cursor.setPosition(6, QTextCursor::KeepAnchor);
    source->setTextCursor(cursor);
    QVERIFY(session.renameObject(id, "renamed.txt", error));
    QCOMPARE(editor.activeEditor(), source);
    QCOMPARE(created.count(), 1);
    editor.showFiles();
    QVERIFY(!editor.activeEditor());
    QVERIFY(editor.openObject(id, error));
    QCOMPARE(editor.activeEditor(), source);
    QCOMPARE(source->textCursor().selectedText(), QStringLiteral("ior "));
    QPointer<QPlainTextEdit> retained(source);
    QVERIFY(session.replaceObject(id, ObjectType::Text, "replacement", error));
    QVERIFY(retained->isReadOnly());
    QVERIFY(editor.activeEditor() != source);
    QCOMPARE(editor.activeEditor()->toPlainText(), QStringLiteral("replacement"));
    QPointer<QPlainTextEdit> discarded = editor.activeEditor();
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(editor.activeEditor(), source);
    QCOMPARE(source->font().pointSizeF(), 17.25);
    QCOMPARE(source->lineWrapMode(), QPlainTextEdit::NoWrap);
    QCOMPARE(source->textCursor().selectedText(), QStringLiteral("ior "));
    QVERIFY(!source->isReadOnly());
    QString added;
    QVERIFY(session.createObject("new.txt", ObjectType::Text, added, error));
    QVERIFY(discarded.isNull());
    QCOMPARE(editor.textEditors().size(), 1);
    QCOMPARE(original->textDocument(error), document);
}

void MultiDocumentEditorTests::plainDisplayRestore()
{
    QTemporaryDir directory;
    const auto path = directory.filePath("plain.zip");
    multidocument::MultiDocumentEditorOptions options;
    options.localStateStorage = std::make_shared<multidocument::SettingsStateStorage>(
        directory.filePath("display.ini"), QSettings::IniFormat);
    QString error;
    QString id;
    {
        MultiDocumentEditor editor(nullptr, options);
        editor.resize(720, 480);
        editor.show();
        id = editor.documentSession().manifest().mainObjectId;
        QVERIFY(editor.openObject(id, error));
        auto *source = editor.activeEditor();
        source->insertPlainText(QString("long ordinary text line ").repeated(200));
        editor.activeEditorAdapter()->setTextPointSize(15.25);
        source->setLineWrapMode(QPlainTextEdit::WidgetWidth);
        auto cursor = source->textCursor();
        cursor.setPosition(200);
        cursor.setPosition(217, QTextCursor::KeepAnchor);
        source->setTextCursor(cursor);
        QVERIFY(editor.save(path, error));
    }
    MultiDocumentEditor restored(nullptr, options);
    restored.resize(720, 480);
    QVERIFY(restored.load(path, error));
    restored.show();
    QTRY_VERIFY(restored.activeEditor());
    auto *source = restored.activeEditor();
    QVERIFY(!qobject_cast<Editor *>(source));
    QCOMPARE(source->font().pointSizeF(), 15.25);
    QCOMPARE(source->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    QCOMPARE(source->textCursor().anchor(), 200);
    QCOMPARE(source->textCursor().position(), 217);
    QCOMPARE(source->document()->availableUndoSteps(), 0);
    QVERIFY(!restored.documentSession().isModified());
    QCOMPARE(restored.documentSession().manifest().mainObjectId, id);
}

QTEST_MAIN(MultiDocumentEditorTests)
