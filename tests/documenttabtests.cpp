#include "documenttabtests.h"

#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "ui/textdocumenttab.h"
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>

EvaluationJob *TabDelayedEvaluator::startEvaluation(const QString &, QObject *parent)
{
    auto *job = new EvaluationJob(parent);
    jobs.append(job);
    QObject::connect(job, &EvaluationJob::cancellationRequested, job, [this] { ++cancellations; });
    return job;
}

TestDocumentTab::TestDocumentTab(EvaluatorRegistry &registry)
    : DocumentTab(*new QStackedWidget)
    , registry(registry)
    , stack(qobject_cast<QStackedWidget *>(widget()))
{
    stack->addWidget(new QLabel("Test view", stack));
    addTextEditor();
    addTextEditor();
    showView();
}

QString TestDocumentTab::documentPath() const
{
    return path;
}

QString TestDocumentTab::displayName() const
{
    return path.isEmpty() ? QStringLiteral("Bundle") : QFileInfo(path).fileName();
}

bool TestDocumentTab::isModified() const
{
    return modified;
}

bool TestDocumentTab::load(const QString &newPath, QString &error)
{
    QFile file(newPath);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    bytes = file.readAll();
    path = newPath;
    modified = false;
    emit documentStateChanged();
    return true;
}

bool TestDocumentTab::save(const QString &newPath, QString &error)
{
    ++saves;
    if (failSave) {
        error = QStringLiteral("Injected tab save failure");
        return false;
    }
    QSaveFile file(newPath);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        error = file.errorString();
        return false;
    }
    path = newPath;
    modified = false;
    emit documentStateChanged();
    return true;
}

QString TestDocumentTab::saveDialogTitle() const
{
    return QStringLiteral("Save bundle");
}

Editor *TestDocumentTab::activeEditor() const
{
    for (const auto &child : children) {
        if (child && child == stack->currentWidget())
            return child.data();
    }
    return nullptr;
}

QList<Editor *> TestDocumentTab::textEditors() const
{
    QList<Editor *> result;
    for (const auto &child : children) {
        if (child)
            result.append(child.data());
    }
    return result;
}

Editor *TestDocumentTab::editor(int index) const
{
    return children.value(index).data();
}

Editor *TestDocumentTab::addTextEditor()
{
    auto *child = new Editor(registry, stack);
    children.append(child);
    stack->addWidget(child);
    observeEditor(*child);
    return child;
}

void TestDocumentTab::selectEditor(int index)
{
    stack->setCurrentWidget(editor(index));
    emit activeEditorChanged();
}

void TestDocumentTab::showView()
{
    stack->setCurrentIndex(0);
    emit activeEditorChanged();
}

void TestDocumentTab::setModified(bool value)
{
    modified = value;
    emit documentStateChanged();
}

void TestDocumentTab::observeAgain(Editor &editor)
{
    observeEditor(editor);
}

QTabWidget *DocumentTabTests::tabs(MainWindow &window)
{
    auto *result = window.findChild<QTabWidget *>("documentTabs");
    if (!result)
        qFatal("Missing document tab container");
    return result;
}

QAction *DocumentTabTests::action(MainWindow &window, const char *name)
{
    auto *result = window.findChild<QAction *>(name);
    if (!result)
        qFatal("Missing action: %s", name);
    return result;
}

QByteArray DocumentTabTests::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Could not read fixture");
    return file.readAll();
}

bool DocumentTabTests::writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

void DocumentTabTests::evaluate(Editor &editor)
{
    editor.setPlainText(">>\ninput\n==delayed\nold\n##");
    auto cursor = editor.document()->find("==delayed");
    cursor.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(cursor);
    QTest::keyClick(&editor, Qt::Key_Return);
}

TabDialogTrace DocumentTabTests::driveDialogs(
    const std::function<void()> &operation,
    QMessageBox::StandardButton answer,
    const QString &filePath,
    const std::function<void()> &onMessage)
{
    TabDialogTrace trace;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *modal = QApplication::activeModalWidget();
        if (auto *file = qobject_cast<QFileDialog *>(modal)) {
            ++trace.fileDialogs;
            trace.titles.append(file->windowTitle());
            file->setOption(QFileDialog::DontConfirmOverwrite);
            if (filePath.isEmpty()) {
                file->reject();
            } else {
                file->selectFile(filePath);
                QMetaObject::invokeMethod(file, "accept", Qt::DirectConnection);
            }
        } else if (auto *message = qobject_cast<QMessageBox *>(modal)) {
            ++trace.messages;
            trace.titles.append(message->windowTitle());
            if (onMessage)
                onMessage();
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

void DocumentTabTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    python = QStandardPaths::findExecutable("python3");
}

void DocumentTabTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void DocumentTabTests::textAdapter()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    EvaluatorRegistry registry;
    Editor editor(registry);
    auto *tab = new TextDocumentTab(editor, "Untitled test");
    QCOMPARE(tab->widget(), &editor);
    QCOMPARE(tab->parent(), &editor);
    QCOMPARE(tab->activeEditor(), &editor);
    QCOMPARE(tab->textEditors(), QList<Editor *>{&editor});
    QCOMPARE(tab->displayName(), QStringLiteral("Untitled test"));
    const auto originalPath = directory.filePath("one.txt");
    const auto otherPath = directory.filePath("two.txt");
    QString error;
    editor.insertPlainText("draft");
    QVERIFY(tab->isModified());
    QVERIFY(tab->save(originalPath, error));
    QVERIFY(!tab->isModified());
    QCOMPARE(tab->documentPath(), originalPath);
    QVERIFY(editor.document()->isUndoAvailable());
    QSignalSpy changed(tab, &DocumentTab::documentStateChanged);
    QVERIFY(tab->save(otherPath, error));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(tab->displayName(), QStringLiteral("two.txt"));
    QCOMPARE(readFile(originalPath), QByteArray("draft"));
    editor.document()->undo();
    QVERIFY(tab->isModified());
    editor.document()->redo();
    QVERIFY(!tab->isModified());
    QVERIFY(!tab->save(directory.filePath("missing/fail.txt"), error));
    QCOMPARE(tab->documentPath(), otherPath);
    QCOMPARE(readFile(otherPath), QByteArray("draft"));
}

void DocumentTabTests::mixedTargetsAndActions()
{
    EvaluatorRegistry registry;
    MainWindow window;
    auto *simple = window.currentDocumentTab();
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(window.currentDocumentTab(), bundle);
    QVERIFY(!qobject_cast<Editor *>(bundle->widget()));
    for (const auto *name :
         {"undoAction",
          "redoAction",
          "cutAction",
          "copyAction",
          "pasteAction",
          "selectAllAction",
          "findReplaceAction",
          "normalSizeAction",
          "lineWrapAction"}) {
        QVERIFY2(!action(window, name)->isEnabled(), name);
    }
    QVERIFY(action(window, "saveAction")->isEnabled());
    QVERIFY(action(window, "saveAsAction")->isEnabled());
    bundle->setModified(true);
    QCOMPARE(tabs(window)->tabText(1), QStringLiteral("Bundle *"));

    bundle->selectEditor(0);
    auto *first = bundle->editor(0);
    first->insertPlainText("first");
    first->selectAll();
    bundle->editor(1)->insertPlainText("second");
    action(window, "cutAction")->trigger();
    QVERIFY(first->toPlainText().isEmpty());
    QCOMPARE(bundle->editor(1)->toPlainText(), QStringLiteral("second"));
    action(window, "undoAction")->trigger();
    QCOMPARE(first->toPlainText(), QStringLiteral("first"));
    action(window, "lineWrapAction")->trigger();
    QCOMPARE(first->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    bundle->selectEditor(1);
    QVERIFY(!action(window, "lineWrapAction")->isChecked());
    bundle->selectEditor(0);
    QVERIFY(action(window, "lineWrapAction")->isChecked());
    first->setReadOnly(true);
    bundle->selectEditor(0);
    QVERIFY(!action(window, "cutAction")->isEnabled());
    QVERIFY(!action(window, "undoAction")->isEnabled());
    QVERIFY(action(window, "copyAction")->isEnabled());
    bundle->showView();
    action(window, "undoAction")->trigger();
    QCOMPARE(first->toPlainText(), QStringLiteral("first"));

    tabs(window)->setCurrentWidget(simple->widget());
    QCOMPARE(window.currentDocumentTab(), simple);
    QVERIFY(action(window, "normalSizeAction")->isEnabled());
    QVERIFY(!action(window, "lineWrapAction")->isChecked());
    QCOMPARE(simple->activeEditor()->lineWrapMode(), QPlainTextEdit::NoWrap);
    QCOMPARE(simple->activeEditor()->font().pointSizeF(), 12.0);
}

void DocumentTabTests::saveAs_data()
{
    QTest::addColumn<QString>("mode");
    for (const auto &mode : QStringList{"success", "success-switched", "cancel", "failure"})
        QTest::newRow(qPrintable(mode)) << mode;
}

void DocumentTabTests::saveAs()
{
    QFETCH(QString, mode);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    EvaluatorRegistry registry;
    MainWindow window;
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    QString error;
    const auto original = directory.filePath("original.bundle");
    const auto other = directory.filePath("other.bundle");
    QVERIFY(bundle->save(original, error));
    bundle->bytes = "current outer bytes";
    bundle->setModified(true);
    bundle->selectEditor(0);
    bundle->editor(0)->insertPlainText("subeditor content");
    bundle->failSave = mode == "failure";
    if (mode == "success-switched")
        QTimer::singleShot(0, [&] { tabs(window)->setCurrentIndex(0); });
    const auto trace = driveDialogs(
        [&] { action(window, "saveAsAction")->trigger(); },
        QMessageBox::Cancel,
        mode == "cancel" ? QString() : other);
    QCOMPARE(trace.fileDialogs, 1);
    QVERIFY(trace.titles.contains("Save bundle"));
    QCOMPARE(readFile(original), QByteArray("whole outer document"));
    QVERIFY(bundle->editor(0)->filePath.isEmpty());
    if (mode.startsWith("success")) {
        QCOMPARE(bundle->documentPath(), other);
        QCOMPARE(readFile(other), QByteArray("current outer bytes"));
        QVERIFY(!bundle->isModified());
        QCOMPARE(tabs(window)->tabText(1), QStringLiteral("other.bundle"));
        QCOMPARE(tabs(window)->tabToolTip(1), other);
        QVERIFY(bundle->editor(0)->document()->isModified());
        if (mode == "success-switched")
            QVERIFY(window.currentDocumentTab() != bundle);
    } else {
        QCOMPARE(bundle->documentPath(), original);
        QVERIFY(bundle->isModified());
        QVERIFY(!QFile::exists(other));
        QCOMPARE(trace.messages, mode == "failure" ? 1 : 0);
    }
}

void DocumentTabTests::duplicateOpenUsesOuterPath()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("already-open.bundle");
    QVERIFY(writeFile(path, "fixture"));
    EvaluatorRegistry registry;
    MainWindow window;
    auto *bundle = new TestDocumentTab(registry);
    QString error;
    QVERIFY(bundle->load(path, error));
    window.addDocumentTab(bundle);
    tabs(window)->setCurrentIndex(0);
    const auto trace
        = driveDialogs([&] { action(window, "openAction")->trigger(); }, QMessageBox::Cancel, path);
    QCOMPARE(trace.fileDialogs, 1);
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(window.currentDocumentTab(), bundle);
    QCOMPARE(bundle->saves, 0);
}

void DocumentTabTests::closeMixedTab_data()
{
    QTest::addColumn<int>("answer");
    QTest::addColumn<bool>("failSave");
    QTest::newRow("cancel") << int(QMessageBox::Cancel) << false;
    QTest::newRow("discard") << int(QMessageBox::Discard) << false;
    QTest::newRow("save") << int(QMessageBox::Save) << false;
    QTest::newRow("failed-save") << int(QMessageBox::Save) << true;
}

void DocumentTabTests::closeMixedTab()
{
    QFETCH(int, answer);
    QFETCH(bool, failSave);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    EvaluatorRegistry registry;
    MainWindow window;
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    QString error;
    const auto path = directory.filePath("close.bundle");
    QVERIFY(bundle->save(path, error));
    bundle->bytes = "changed";
    bundle->setModified(true);
    bundle->failSave = failSave;
    QPointer<QWidget> closing(bundle->widget());
    const auto trace = driveDialogs(
        [&] { action(window, "closeAction")->trigger(); }, QMessageBox::StandardButton(answer));
    QVERIFY(trace.messages >= 1);
    if (answer == QMessageBox::Cancel || failSave) {
        QCOMPARE(tabs(window)->count(), 2);
        QCOMPARE(window.currentDocumentTab(), bundle);
        QVERIFY(bundle->isModified());
        QCOMPARE(readFile(path), QByteArray("whole outer document"));
    } else {
        QCOMPARE(tabs(window)->count(), 1);
        QTRY_VERIFY(closing.isNull());
        QCOMPARE(
            readFile(path),
            answer == QMessageBox::Save ? QByteArray("changed")
                                        : QByteArray("whole outer document"));
    }
}

void DocumentTabTests::closeAfterTabMove()
{
    EvaluatorRegistry registry;
    MainWindow window;
    auto *original = window.currentDocumentTab();
    auto *bundle = new TestDocumentTab(registry);
    bundle->setModified(true);
    window.addDocumentTab(bundle);
    const auto trace = driveDialogs(
        [&] { action(window, "closeAction")->trigger(); },
        QMessageBox::Discard,
        {},
        [&] { tabs(window)->tabBar()->moveTab(1, 0); });
    QCOMPARE(trace.messages, 1);
    QCOMPARE(tabs(window)->count(), 1);
    QCOMPARE(window.currentDocumentTab(), original);
    action(window, "closeAction")->trigger();
    QCOMPARE(tabs(window)->count(), 0);
    QVERIFY(!window.currentDocumentTab());
    QVERIFY(!action(window, "saveAction")->isEnabled());
    QVERIFY(!action(window, "closeAction")->isEnabled());
    QVERIFY(!action(window, "normalSizeAction")->isEnabled());
    action(window, "newTextAction")->trigger();
    QCOMPARE(tabs(window)->count(), 1);
    QVERIFY(window.currentDocumentTab()->activeEditor());
}

void DocumentTabTests::hiddenEvaluationLifecycle()
{
    EvaluatorRegistry registry;
    auto evaluator = std::make_unique<TabDelayedEvaluator>();
    auto *delayed = evaluator.get();
    registry.addEvaluator("delayed", std::move(evaluator));
    MainWindow window;
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    evaluate(*bundle->editor(0));
    evaluate(*bundle->editor(1));
    QCOMPARE(bundle->activeEvaluationCount(), 2);
    QCOMPARE(
        window.findChild<QLabel *>("lookupStatus")->text(),
        QStringLiteral("Pending evaluations: 2"));
    QVERIFY(!bundle->activeEditor());
    const auto before = bundle->editor(0)->toPlainText();
    action(window, "cancelEvaluationsAction")->trigger();
    QCOMPARE(delayed->cancellations, 2);
    QCOMPARE(bundle->activeEvaluationCount(), 0);
    QVERIFY(window.findChild<QLabel *>("lookupStatus")->text().isEmpty());
    for (const auto &job : delayed->jobs) {
        if (job)
            job->finish({true, "late result"});
    }
    QCOMPARE(bundle->editor(0)->toPlainText(), before);
}

void DocumentTabTests::cancelBeforeClosePrompt()
{
    EvaluatorRegistry registry;
    auto evaluator = std::make_unique<TabDelayedEvaluator>();
    auto *delayed = evaluator.get();
    registry.addEvaluator("delayed", std::move(evaluator));
    MainWindow window;
    window.show();
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    evaluate(*bundle->editor(0));
    bundle->setModified(true);
    bool cancelledBeforePrompt = false;
    const auto before = bundle->editor(0)->toPlainText();
    driveDialogs(
        [&] { action(window, "closeAction")->trigger(); },
        QMessageBox::Cancel,
        {},
        [&] {
            cancelledBeforePrompt = delayed->cancellations == 1
                                    && bundle->activeEvaluationCount() == 0;
            for (const auto &job : delayed->jobs) {
                if (job)
                    job->finish({true, "late"});
            }
        });
    QVERIFY(cancelledBeforePrompt);
    QCOMPARE(tabs(window)->count(), 2);
    QCOMPARE(bundle->editor(0)->toPlainText(), before);
}

void DocumentTabTests::applicationCloseCancelsHiddenWork()
{
    EvaluatorRegistry registry;
    auto evaluator = std::make_unique<TabDelayedEvaluator>();
    auto *delayed = evaluator.get();
    registry.addEvaluator("delayed", std::move(evaluator));
    MainWindow window;
    window.show();
    auto *first = new TestDocumentTab(registry);
    auto *second = new TestDocumentTab(registry);
    window.addDocumentTab(first);
    window.addDocumentTab(second);
    evaluate(*first->editor(0));
    evaluate(*second->editor(1));
    first->setModified(true);
    bool cancelledBeforePrompt = false;
    bool closed = true;
    const auto trace = driveDialogs(
        [&] { closed = window.close(); },
        QMessageBox::Cancel,
        {},
        [&] { cancelledBeforePrompt = delayed->cancellations == 2; });
    QCOMPARE(trace.messages, 1);
    QVERIFY(cancelledBeforePrompt);
    QVERIFY(!closed);
    QVERIFY(window.isVisible());
    QCOMPARE(first->activeEvaluationCount(), 0);
    QCOMPARE(second->activeEvaluationCount(), 0);
}

void DocumentTabTests::applicationCloseAfterTabMove()
{
    EvaluatorRegistry registry;
    MainWindow window;
    window.show();
    auto *simple = window.currentDocumentTab();
    simple->activeEditor()->insertPlainText("simple draft");
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    bundle->setModified(true);
    QStringList questions;
    bool closed = false;
    const auto trace = driveDialogs(
        [&] { closed = window.close(); },
        QMessageBox::Discard,
        {},
        [&] {
            auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (message)
                questions.append(message->text());
            tabs(window)->tabBar()->moveTab(0, 1);
        });
    QVERIFY(closed);
    QCOMPARE(trace.messages, 2);
    QCOMPARE(questions.count("Save changes to " + simple->displayName() + "?"), 1);
    QCOMPARE(questions.count("Save changes to Bundle?"), 1);
}

void DocumentTabTests::notificationsAndDynamicEditors()
{
    EvaluatorRegistry registry;
    auto evaluator = std::make_unique<TabDelayedEvaluator>();
    auto *delayed = evaluator.get();
    registry.addEvaluator("delayed", std::move(evaluator));
    MainWindow window;
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    auto *dynamic = bundle->addTextEditor();
    bundle->observeAgain(*dynamic);
    QSignalSpy diagnostics(bundle, &DocumentTab::diagnostic);
    emit dynamic->diagnostic("test diagnostic");
    QCOMPARE(diagnostics.count(), 1);
    QCOMPARE(
        window.findChild<QPlainTextEdit *>("outputPane")->toPlainText(),
        QStringLiteral("Bundle: test diagnostic"));
    evaluate(*dynamic);
    QCOMPARE(bundle->activeEvaluationCount(), 1);
    QCOMPARE(
        window.findChild<QLabel *>("lookupStatus")->text(),
        QStringLiteral("Pending evaluations: 1"));
    delete dynamic;
    QCOMPARE(delayed->cancellations, 1);
    QCOMPARE(bundle->activeEvaluationCount(), 0);
    QVERIFY(window.findChild<QLabel *>("lookupStatus")->text().isEmpty());
}

void DocumentTabTests::hiddenMacros_data()
{
    QTest::addColumn<bool>("changeInterpreter");
    QTest::newRow("restart") << false;
    QTest::newRow("interpreter-change") << true;
}

void DocumentTabTests::hiddenMacros()
{
    QFETCH(bool, changeInterpreter);
    if (python.isEmpty())
        QSKIP("Python 3 is unavailable");
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto macro = directory.filePath("a.py");
    QVERIFY(writeFile(
        macro,
        "import builtins, time\nfrom pathlib import Path\n"
        "def macro(txt):\n"
        "    builtins.tab_test_count = getattr(builtins, 'tab_test_count', 0) + 1\n"
        "    if txt == 'hold':\n"
        "        Path(__file__).with_suffix('.started').touch()\n"
        "        time.sleep(1)\n"
        "    return txt.upper() + ':' + str(builtins.tab_test_count)\n"));
    QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    EvaluatorRegistry registry;
    MainWindow window(directory.path());
    auto *bundle = new TestDocumentTab(registry);
    window.addDocumentTab(bundle);
    bundle->selectEditor(0);
    auto *hidden = bundle->editor(0);
    hidden->setPlainText("hold");
    hidden->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_VERIFY(QFile::exists(directory.filePath("a.started")));
    bundle->showView();
    QVERIFY(!action(window, "runMacroAction")->isEnabled());
    QCOMPARE(window.findChild<QLabel *>("macroStatus")->text(), QStringLiteral("Pending macros: 1"));
    action(window, "newTextAction")->trigger();
    auto *simple = window.currentDocumentTab()->activeEditor();
    simple->setPlainText("queued");
    simple->selectAll();
    action(window, "runMacroAction")->trigger();
    QCOMPARE(window.findChild<QLabel *>("macroStatus")->text(), QStringLiteral("Pending macros: 2"));
    if (changeInterpreter) {
        bool prompted = false;
        QTimer::singleShot(0, [&] {
            auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (input) {
                prompted = true;
                input->setTextValue({});
                input->accept();
            }
        });
        action(window, "pythonInterpreterAction")->trigger();
        QVERIFY(prompted);
    } else {
        action(window, "restartMacroInterpreterAction")->trigger();
    }
    QVERIFY(!hidden->macroIsRunning());
    QVERIFY(!simple->macroIsRunning());
    QCOMPARE(hidden->toPlainText(), QStringLiteral("hold"));
    QCOMPARE(simple->toPlainText(), QStringLiteral("queued"));
    QVERIFY(window.findChild<QLabel *>("macroStatus")->text().isEmpty());
    QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/pythonInterpreter", python);
    simple->setPlainText("quick");
    simple->selectAll();
    action(window, "runMacroAction")->trigger();
    QTRY_COMPARE(simple->toPlainText(), QStringLiteral("QUICK:1"));
}

QTEST_MAIN(DocumentTabTests)
