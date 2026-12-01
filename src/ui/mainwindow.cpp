#include "mainwindow.h"
#include "documenttab.h"
#include "editor.h"
#include "evaluators/macro/macroevaluator.h"
#include "evaluators/sanskrit/sanskritevaluator.h"
#include "evaluators/test/testevaluator.h"
#include "macroselector.h"
#include "multidocument/multidocumenteditor.h"
#include "multidocument/multidocumenttab.h"
#include "textdocumenttab.h"
#include <memory>
#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTextCursor>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString &macroDirectory, const QString &runtimeDirectory)
    : macroService(runtimeDirectory)
{
    Q_INIT_RESOURCE(icons);
    setWindowTitle("ToyLisp");
    resize(1100, 760);

    auto *vertical = new QSplitter(Qt::Vertical, this);
    auto *horizontal = new QSplitter(Qt::Horizontal, vertical);
    editors = new QTabWidget(horizontal);
    editors->setObjectName("documentTabs");
    editors->setTabsClosable(true);
    editors->setMovable(true);
    editors->setDocumentMode(true);

    auto *auxiliary = new QTabWidget(horizontal);
    auto *placeholder = new QLabel("Auxiliary views", auxiliary);
    placeholder->setAlignment(Qt::AlignCenter);
    auxiliary->addTab(placeholder, "Tools");

    auto *bottom = new QTabWidget(vertical);
    output = new QPlainTextEdit(bottom);
    output->setObjectName("outputPane");
    output->setReadOnly(true);
    output->setMaximumBlockCount(2000);
    bottom->addTab(output, "Output");

    horizontal->setSizes({850, 250});
    vertical->setSizes({550, 150});
    horizontal->setStretchFactor(0, 1);
    vertical->setStretchFactor(0, 1);
    setCentralWidget(vertical);
    connect(editors, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);

    auto *file = menuBar()->addMenu("&File");
    auto *edit = menuBar()->addMenu("&Edit");
    auto *view = menuBar()->addMenu("&View");
    auto *actions = menuBar()->addMenu("&Actions");
    auto *restartMacros = actions->addAction("&Restart Macro Interpreter");
    restartMacros->setObjectName("restartMacroInterpreterAction");
    connect(restartMacros, &QAction::triggered, this, [this] {
        for (int i = 0; i < editors->count(); ++i) {
            if (auto *tab = tabAt(i))
                tab->cancelMacros();
        }
        macroService.restart();
        statusBar()->showMessage("Macro interpreter reset; it will start with the next macro", 10000);
    });
    auto *normalSize = view->addAction("&Normal Size");
    normalSize->setObjectName("normalSizeAction");
    normalSize->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    textActions.append(normalSize);
    connect(normalSize, &QAction::triggered, this, [this] {
        if (auto *editor = currentEditor())
            editor->resetTextSize();
    });

    auto *lineWrap = view->addAction(QIcon(":/icons/line-wrap.svg"), "&Line Wrap");
    lineWrapAction = lineWrap;
    lineWrap->setObjectName("lineWrapAction");
    lineWrap->setCheckable(true);
    lineWrap->setEnabled(false);
    connect(lineWrap, &QAction::triggered, this, [this](bool checked) {
        if (auto *editor = currentEditor())
            editor->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    });

    auto wordEvaluator = std::make_unique<SanskritEvaluator>(sanskrit);
    auto *sanskritEvaluator = wordEvaluator.get();
    registry.addEvaluator("sanskrit", std::move(wordEvaluator));
    registry.addEvaluator("sanskrit-verse", std::make_unique<SanskritVerseEvaluator>(sanskrit));
    registry.addEvaluator("test", std::make_unique<TestEvaluator>());
    auto evaluator = std::make_unique<MacroEvaluator>(macroService);
    macroEvaluator = evaluator.get();
    registry.addEvaluator("macro", std::move(evaluator));

    auto *sanskritMenu = menuBar()->addMenu("&Sanskrit");
    auto *macrosMenu = menuBar()->addMenu("&Macros");
    macrosMenu->setObjectName("macrosMenu");
    auto *python = macrosMenu->addAction("&Python Interpreter…");
    python->setObjectName("pythonInterpreterAction");
    connect(python, &QAction::triggered, this, &MainWindow::choosePythonInterpreter);

    auto *languages = sanskritMenu->addMenu("Result &Language");
    auto *languageGroup = new QActionGroup(this);
    const QString savedLanguage
        = QSettings("ToyLisp", "ToyLisp").value("sanskrit/resultLanguage", "de").toString();
    for (const auto &code : {QString("de"), QString("en")}) {
        const bool german = code == "de";
        auto *action = languages->addAction(
            german ? "&German (Petersburg)" : "&English (Monier-Williams)");
        action->setObjectName("sanskritLanguage_" + code);
        action->setCheckable(true);
        languageGroup->addAction(action);
        const bool selected = code == savedLanguage || (german && savedLanguage != "en");
        action->setChecked(selected);
        if (selected) {
            sanskritEvaluator->setDictionary(
                german ? sanskrit::Dictionary::Pwg : sanskrit::Dictionary::Mw);
            macroService.setResultLanguage(code);
        }
        connect(action, &QAction::triggered, this, [this, sanskritEvaluator, code, german] {
            sanskritEvaluator->setDictionary(
                german ? sanskrit::Dictionary::Pwg : sanskrit::Dictionary::Mw);
            macroService.setResultLanguage(code);
            QSettings("ToyLisp", "ToyLisp").setValue("sanskrit/resultLanguage", code);
        });
    }

    auto *cancelLookup = sanskritMenu->addAction("&Cancel Pending Work in This Tab");
    cancelWorkAction = cancelLookup;
    cancelLookup->setObjectName("cancelEvaluationsAction");
    cancelLookup->setShortcut(QKeySequence(Qt::Key_Escape));
    connect(cancelLookup, &QAction::triggered, this, [this] {
        if (auto *tab = currentDocumentTab())
            tab->cancelPendingWork();
    });

    auto *toolbar = addToolBar("File");
    toolbar->setObjectName("fileToolbar");
    auto addFileAction = [&](QString title, QString icon, QKeySequence key, auto function) {
        auto *action = file->addAction(QIcon(icon), title);
        action->setShortcut(key);
        connect(action, &QAction::triggered, this, function);
        toolbar->addAction(action);
        return action;
    };
    addFileAction("&New", ":/icons/new.svg", QKeySequence::New, [this] {
        addEditor();
    })->setObjectName("newTextAction");
    addFileAction("New &MultiDocument", ":/icons/new-multidocument.svg", QKeySequence(), [this] {
        addMultiDocument();
    })->setObjectName("newMultiDocumentAction");
    addFileAction("&Open…", ":/icons/open.svg", QKeySequence::Open, [this] {
        openFile();
    })->setObjectName("openAction");
    saveAction = addFileAction("&Save", ":/icons/save.svg", QKeySequence::Save, [this] {
        saveTab(currentDocumentTab());
    });
    saveAction->setObjectName("saveAction");

    auto *saveAs = file->addAction("Save &As…");
    saveAsAction = saveAs;
    saveAs->setObjectName("saveAsAction");
    saveAs->setShortcut(QKeySequence::SaveAs);
    connect(saveAs, &QAction::triggered, this, [this] { saveTab(currentDocumentTab(), true); });
    auto *close = file->addAction("&Close");
    closeAction = close;
    close->setObjectName("closeAction");
    close->setShortcut(QKeySequence::Close);
    connect(close, &QAction::triggered, this, [this] { closeTab(editors->currentIndex()); });
    file->addSeparator();
    auto *quit = file->addAction("&Quit");
    quit->setShortcut(QKeySequence::Quit);
    connect(quit, &QAction::triggered, this, &QWidget::close);

    auto addEditAction =
        [&](QString title, const QString &name, QKeySequence key, auto function, bool writes) {
            auto *action = edit->addAction(title);
            action->setObjectName(name);
            action->setShortcut(key);
            (writes ? writeActions : textActions).append(action);
            connect(action, &QAction::triggered, this, [this, function] {
                if (auto *editor = currentEditor())
                    (editor->*function)();
            });
        };
    addEditAction("&Undo", "undoAction", QKeySequence::Undo, &Editor::undo, true);
    addEditAction("&Redo", "redoAction", QKeySequence::Redo, &Editor::redo, true);
    edit->addSeparator();
    addEditAction("Cu&t", "cutAction", QKeySequence::Cut, &Editor::cut, true);
    addEditAction("&Copy", "copyAction", QKeySequence::Copy, &Editor::copy, false);
    addEditAction("&Paste", "pasteAction", QKeySequence::Paste, &Editor::paste, true);
    addEditAction(
        "Select &All", "selectAllAction", QKeySequence::SelectAll, &Editor::selectAll, false);

    auto *find = edit->addAction("&Find / Replace…");
    find->setObjectName("findReplaceAction");
    textActions.append(find);
    find->setShortcuts({QKeySequence::Find, QKeySequence::Replace});
    connect(find, &QAction::triggered, this, &MainWindow::findReplace);

    toolbar->addSeparator();
    backAction = view->addAction(style()->standardIcon(QStyle::SP_ArrowBack), tr("Back"));
    backAction->setObjectName("navigateBackAction");
    forwardAction = view->addAction(style()->standardIcon(QStyle::SP_ArrowForward), tr("Forward"));
    forwardAction->setObjectName("navigateForwardAction");
    toolbar->addAction(backAction);
    toolbar->addAction(forwardAction);
    connect(backAction, &QAction::triggered, this, [this] {
        if (auto *tab = currentDocumentTab())
            tab->navigateBack();
    });
    connect(forwardAction, &QAction::triggered, this, [this] {
        if (auto *tab = currentDocumentTab())
            tab->navigateForward();
    });
    toolbar->addSeparator();
    toolbar->addAction(lineWrap);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(" Default evaluator: ", toolbar));
    auto *selector = new QComboBox(toolbar);
    selector->addItem("Arithmetic", "arith");
    selector->addItem("Macro", "macro");
    selector->addItem("Sanskrit Lookup", "sanskrit");
    selector->addItem("Sanskrit Verse (Dharmamitra + MW)", "sanskrit-verse");
    selector->addItem("Test", "test");
    selector->setObjectName("evaluatorSelector");
    toolbar->addWidget(selector);
    connect(selector, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, selector] {
        registry.defaultName = selector->currentData().toString();
    });

    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(" Macro: ", toolbar));
    macroSelector = new MacroSelector(
        macroDirectory.isEmpty() ? QString::fromUtf8(TOYLISP_PYTHON_MACRO_DIRECTORY)
                                 : macroDirectory,
        toolbar);
    toolbar->addWidget(macroSelector);
    runMacroAction = toolbar->addAction("Run Macro");
    runMacroAction->setObjectName("runMacroAction");
    runMacroAction->setToolTip("Replace the selected text using the selected Python macro");
    connect(runMacroAction, &QAction::triggered, this, [this] {
        if (auto *editor = currentEditor(); editor && macroSelector->currentIndex() >= 0) {
            macroService.setInterpreter(
                QSettings("ToyLisp", "ToyLisp").value("sanskrit/pythonInterpreter").toString());
            editor->runMacro(macroService, macroSelector->currentData().toString());
        }
    });
    connect(macroSelector, &MacroSelector::macrosChanged, this, &MainWindow::updateMacroActivity);
    connect(
        macroSelector,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        &MainWindow::updateMacroActivity);
    connect(editors, &QTabWidget::currentChanged, this, &MainWindow::updateActions);

    statusBar()->showMessage("Ready — enter >>, input, then == and Return to evaluate");
    lookupStatus = new QLabel(this);
    lookupStatus->setObjectName("lookupStatus");
    statusBar()->addPermanentWidget(lookupStatus);
    macroStatus = new QLabel(this);
    macroStatus->setObjectName("macroStatus");
    statusBar()->addPermanentWidget(macroStatus);
    addEditor();

    const QString interpreter
        = QSettings("ToyLisp", "ToyLisp").value("sanskrit/pythonInterpreter").toString();
    macroService.setInterpreter(interpreter);
    const QString pythonError = sanskritService.setPythonInterpreter(interpreter);
    if (!pythonError.isEmpty())
        statusBar()->showMessage(pythonError);
}

MainWindow::~MainWindow()
{
    cancelPendingWork();
    // QWidget deletes children before QObject disconnects this receiver. Tear
    // down the tabs while their registry/services and our member state live.
    for (auto *source : findChildren<QObject *>())
        QObject::disconnect(source, nullptr, this, nullptr);
    tabsByWidget.clear();
    delete takeCentralWidget();
}

void MainWindow::choosePythonInterpreter()
{
    QSettings settings("ToyLisp", "ToyLisp");
    const QString key = "sanskrit/pythonInterpreter";
    bool accepted = false;
    QString path = QInputDialog::getText(
                       this,
                       "Python Interpreter",
                       "Python executable for macros and legacy Sanskrit verse analysis.\n"
                       "Install the packages required by your chosen macros; legacy verse\n"
                       "analysis needs requests and indic-transliteration.\n"
                       "Leave blank to disable macros and legacy verse analysis.",
                       QLineEdit::Normal,
                       settings.value(key).toString(),
                       &accepted)
                       .trimmed();
    if (!accepted)
        return;

    if (path.startsWith("~/"))
        path.replace(0, 1, QDir::homePath());
    const QFileInfo executable(path);
    if (!path.isEmpty()
        && (!executable.isAbsolute() || !executable.isFile() || !executable.isExecutable())) {
        QMessageBox::warning(this, "Python Interpreter", "Enter the absolute path to an executable.");
        return;
    }

    const auto error = sanskritService.setPythonInterpreter(path);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "Python Interpreter", error);
        return;
    }
    if (path != settings.value(key).toString()) {
        for (int i = 0; i < editors->count(); ++i) {
            if (auto *tab = tabAt(i))
                tab->cancelMacros();
        }
    }
    settings.setValue(key, path);
    macroService.setInterpreter(path);
}

Editor *MainWindow::currentEditor() const
{
    const auto *tab = currentDocumentTab();
    return tab ? tab->activeEditor() : nullptr;
}

DocumentTab *MainWindow::tabAt(int index) const
{
    return tabsByWidget.value(editors->widget(index)).data();
}

DocumentTab *MainWindow::currentDocumentTab() const
{
    return tabAt(editors->currentIndex());
}

void MainWindow::addDocumentTab(DocumentTab *tab)
{
    if (!tab || !tab->widget())
        return;
    auto *widget = tab->widget();
    if (tabsByWidget.contains(widget)) {
        editors->setCurrentWidget(widget);
        return;
    }

    tabsByWidget.insert(widget, tab);
    connect(tab, &DocumentTab::documentStateChanged, this, [this, tab] { updateTitle(tab); });
    connect(tab, &DocumentTab::activeEditorChanged, this, &MainWindow::updateActions);
    connect(tab, &DocumentTab::textActionsChanged, this, &MainWindow::updateActions);
    connect(tab, &DocumentTab::activityChanged, this, &MainWindow::updateActions);
    connect(tab, &DocumentTab::navigationChanged, this, &MainWindow::updateActions);
    connect(tab, &DocumentTab::diagnostic, this, [this, tab](const QString &message) {
        const auto index = editors->indexOf(tab->widget());
        if (index < 0)
            return;
        output->appendPlainText(editors->tabText(index) + ": " + message);
        statusBar()->showMessage(message, 10000);
    });
    connect(tab, &QObject::destroyed, this, [this, widget] { tabsByWidget.remove(widget); });
    editors->addTab(widget, tab->displayName());
    editors->setCurrentWidget(widget);
    updateTitle(tab);
    updateActions();
}

Editor *MainWindow::addEditor()
{
    auto *editor = new Editor(registry, editors);
    editor->setProperty("untitledName", QString("Untitled %1").arg(++untitledCount));
    addDocumentTab(new TextDocumentTab(*editor, editor->property("untitledName").toString()));
    editor->setFocus();
    return editor;
}

void MainWindow::addMultiDocument()
{
    auto *editor = new MultiDocumentEditor(editors, toylisp::multiDocumentEditorOptions(registry));
    addDocumentTab(
        new MultiDocumentTab(*editor, tr("MultiDocument %1").arg(++untitledMultiDocumentCount)));
    editor->setFocus();
}

void MainWindow::updateActions()
{
    const auto *tab = currentDocumentTab();
    const auto *editor = currentEditor();
    saveAction->setEnabled(tab != nullptr);
    saveAsAction->setEnabled(tab != nullptr);
    closeAction->setEnabled(tab != nullptr);
    cancelWorkAction->setEnabled(tab != nullptr);
    backAction->setEnabled(tab && tab->canNavigateBack());
    forwardAction->setEnabled(tab && tab->canNavigateForward());
    for (auto *action : textActions)
        action->setEnabled(editor != nullptr);
    for (auto *action : writeActions)
        action->setEnabled(editor && !editor->isReadOnly());
    lineWrapAction->setEnabled(editor != nullptr);
    lineWrapAction->setChecked(editor && editor->lineWrapMode() == QPlainTextEdit::WidgetWidth);
    updateEvaluationActivity();
    updateMacroActivity();
}

void MainWindow::updateEvaluationActivity()
{
    int count = 0;
    for (int i = 0; i < editors->count(); ++i) {
        if (const auto *tab = tabAt(i))
            count += tab->activeEvaluationCount();
    }
    lookupStatus->setText(count ? QString("Pending evaluations: %1").arg(count) : QString());
}

void MainWindow::updateMacroActivity()
{
    macroEvaluator->setMacro(macroSelector->currentData().toString());
    const auto *editor = currentEditor();
    runMacroAction->setEnabled(
        editor && editor->textCursor().hasSelection() && !editor->isReadOnly()
        && !editor->macroIsRunning() && macroSelector->currentIndex() >= 0);

    int count = 0;
    for (int i = 0; i < editors->count(); ++i) {
        if (const auto *tab = tabAt(i))
            count += tab->activeMacroCount();
    }
    macroStatus->setText(count ? QString("Pending macros: %1").arg(count) : QString());
}

void MainWindow::updateTitle(DocumentTab *tab)
{
    const auto index = editors->indexOf(tab->widget());
    if (index < 0)
        return;
    editors->setTabText(index, tab->displayName() + (tab->isModified() ? " *" : ""));
    editors->setTabToolTip(index, tab->documentPath());
}

void MainWindow::openFile()
{
    const auto path = QFileDialog::getOpenFileName(
        this,
        tr("Open document"),
        {},
        tr("All files (*);;MultiDocument archives (*.zip);;Text files (*.txt *.html *.htm *.css)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!openDocument(path, error)) {
        output->appendPlainText(tr("Open failed: %1 — %2").arg(path, error));
        QMessageBox::warning(this, tr("Open failed"), error);
    }
}

bool MainWindow::openDocument(const QString &path, QString &error)
{
    error.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = tr("Could not open %1: %2").arg(path, file.errorString());
        return false;
    }
    for (int i = 0; i < editors->count(); ++i) {
        const auto *tab = tabAt(i);
        if (tab && !tab->documentPath().isEmpty()
            && QFileInfo(tab->documentPath()).canonicalFilePath()
                   == QFileInfo(path).canonicalFilePath()) {
            editors->setCurrentIndex(i);
            return true;
        }
    }

    const auto signature = file.peek(4);
    if (file.error() != QFileDevice::NoError) {
        error = file.errorString();
        return false;
    }
    const bool archive = QFileInfo(path).suffix().compare("zip", Qt::CaseInsensitive) == 0
                         || signature == QByteArray("PK\003\004", 4)
                         || signature == QByteArray("PK\005\006", 4)
                         || signature == QByteArray("PK\007\010", 4);
    file.close();

    std::unique_ptr<QWidget> candidate;
    DocumentTab *tab;
    if (archive) {
        auto editor = std::make_unique<MultiDocumentEditor>(
            nullptr, toylisp::multiDocumentEditorOptions(registry));
        tab = new MultiDocumentTab(*editor, tr("MultiDocument"));
        candidate = std::move(editor);
    } else {
        auto editor = std::make_unique<Editor>(registry);
        tab = new TextDocumentTab(*editor, tr("Untitled"));
        candidate = std::move(editor);
    }
    if (!tab->load(path, error)) {
        return false;
    }
    addDocumentTab(tab);
    candidate.release();
    tab->widget()->setFocus();
    return true;
}

bool MainWindow::saveTab(DocumentTab *tab, bool saveAs)
{
    if (!tab)
        return true;
    QPointer<DocumentTab> target(tab);
    QString path = tab->documentPath();
    if (path.isEmpty() || saveAs) {
        tab->cancelPendingWork();
        QFileDialog dialog(this, tab->saveDialogTitle(), path, tab->fileDialogFilter());
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setFileMode(QFileDialog::AnyFile);
        dialog.setDefaultSuffix(tab->defaultSuffix());
        path = dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    }
    if (!target)
        return false;
    if (path.isEmpty())
        return false;

    QString error;
    if (!target->save(path, error)) {
        output->appendPlainText(tr("Save failed: %1 — %2").arg(path, error));
        QMessageBox::warning(this, "Save failed", error);
        return false;
    }
    updateTitle(target);
    return true;
}

bool MainWindow::confirmClose(DocumentTab *tab)
{
    if (!tab || !tab->isModified())
        return true;

    QPointer<DocumentTab> target(tab);
    auto answer = QMessageBox::question(
        this,
        "Unsaved changes",
        "Save changes to " + tab->displayName() + "?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    if (answer == QMessageBox::Cancel)
        return false;
    return target && (answer == QMessageBox::Discard || saveTab(target));
}

void MainWindow::closeTab(int index)
{
    QPointer<DocumentTab> tab(tabAt(index));
    if (!tab)
        return;
    tab->cancelPendingWork();
    if (!confirmClose(tab) || !tab)
        return;
    tab->saveDisplayState();
    auto *widget = tab->widget();
    editors->removeTab(editors->indexOf(widget));
    widget->deleteLater();
}

void MainWindow::cancelPendingWork()
{
    for (int i = 0; i < editors->count(); ++i) {
        if (auto *tab = tabAt(i))
            tab->cancelPendingWork();
    }
    macroService.restart();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Modal save prompts process events; no pending work may dirty an already checked tab.
    cancelPendingWork();

    QList<QPointer<DocumentTab>> targets;
    for (int i = 0; i < editors->count(); ++i) {
        if (auto *tab = tabAt(i))
            targets.append(tab);
    }
    for (const auto &tab : targets) {
        if (tab && !confirmClose(tab)) {
            event->ignore();
            return;
        }
    }

    for (const auto &tab : targets) {
        if (tab)
            tab->saveDisplayState();
    }
    event->accept();
}

void MainWindow::findReplace()
{
    QPointer<Editor> editor(currentEditor());
    if (!editor)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Find / Replace");
    auto *layout = new QFormLayout(&dialog);
    QLineEdit search, replacement;
    QLabel feedback;
    QPushButton next("Find next"), replace("Replace"), all("Replace all");
    replace.setEnabled(!editor->isReadOnly());
    all.setEnabled(!editor->isReadOnly());
    layout->addRow("Find (case-sensitive)", &search);
    layout->addRow("Replace with", &replacement);
    layout->addRow(&next, &replace);
    layout->addRow(&all);
    layout->addRow(&feedback);

    auto findNext = [&] {
        if (!editor || search.text().isEmpty())
            return;
        bool found = editor->find(search.text(), QTextDocument::FindCaseSensitively);
        if (!found) {
            auto original = editor->textCursor();
            editor->moveCursor(QTextCursor::Start);
            found = editor->find(search.text(), QTextDocument::FindCaseSensitively);
            if (!found)
                editor->setTextCursor(original);
        }
        feedback.setText(found ? "Match selected" : "No match");
    };

    connect(&next, &QPushButton::clicked, &dialog, findNext);

    connect(&replace, &QPushButton::clicked, &dialog, [&] {
        if (!editor || editor->isReadOnly())
            return;
        auto cursor = editor->textCursor();
        if (!search.text().isEmpty() && cursor.selectedText() == search.text())
            cursor.insertText(replacement.text());
        findNext();
    });

    connect(&all, &QPushButton::clicked, &dialog, [&] {
        if (!editor || editor->isReadOnly() || search.text().isEmpty())
            return;

        auto group = editor->textCursor();
        group.beginEditBlock();
        QTextCursor cursor(editor->document());
        int count = 0;
        while (true) {
            cursor = editor->document()
                         ->find(search.text(), cursor, QTextDocument::FindCaseSensitively);
            if (cursor.isNull())
                break;
            cursor.insertText(replacement.text());
            ++count;
        }

        group.endEditBlock();
        feedback.setText(QString("Replaced %1 occurrences").arg(count));
    });

    dialog.exec();
}
