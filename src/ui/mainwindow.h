#pragma once

#include "evaluators/evaluator.h"
#include "macro/pythonmacroservice.h"
#include "sanskrit/sanskrit.h"
#include "sanskrit/sanskritserviceqt.h"
#include <QHash>
#include <QList>
#include <QMainWindow>
#include <QPointer>

class DocumentTab;
class Editor;
class QTabWidget;
class QPlainTextEdit;
class QLabel;
class QAction;
class MacroSelector;
class MacroEvaluator;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const QString &macroDirectory = {}, const QString &runtimeDirectory = {});

    ~MainWindow() override;

    // Registers a controller and takes ownership of its associated tab widget.
    void addDocumentTab(DocumentTab *tab);

    DocumentTab *currentDocumentTab() const;

    // Load and validate a candidate before publishing a new tab. No modal UI.
    bool openDocument(const QString &path, QString &error);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    sanskrit::SanskritServiceQt sanskritService;
    sanskrit::Sanskrit sanskrit{sanskritService};
    EvaluatorRegistry registry;
    PythonMacroService macroService;
    MacroEvaluator *macroEvaluator;
    QTabWidget *editors;
    QHash<QWidget *, QPointer<DocumentTab>> tabsByWidget;
    QPlainTextEdit *output;
    QLabel *lookupStatus;
    QLabel *macroStatus;
    MacroSelector *macroSelector;
    QAction *runMacroAction;
    QAction *lineWrapAction;
    QAction *saveAction;
    QAction *saveAsAction;
    QAction *closeAction;
    QAction *cancelWorkAction;
    QAction *backAction;
    QAction *forwardAction;
    QList<QAction *> textActions;
    QList<QAction *> writeActions;
    int untitledCount = 0;
    int untitledMultiDocumentCount = 0;

    Editor *currentEditor() const;

    DocumentTab *tabAt(int index) const;

    Editor *addEditor();

    void addMultiDocument();

    void openFile();

    bool saveTab(DocumentTab *tab, bool saveAs = false);

    bool confirmClose(DocumentTab *tab);

    void closeTab(int index);

    void updateTitle(DocumentTab *tab);

    void updateActions();

    void findReplace();

    void cancelPendingWork();

    void updateEvaluationActivity();

    void updateMacroActivity();

    void choosePythonInterpreter();
};
