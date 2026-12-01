#pragma once

#include "evaluators/evaluator.h"
#include "multidocument/multidocumentsession.h"
#include <functional>
#include <QColor>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QtTest>

class QAction;
class Editor;
class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
class QTabWidget;

class ObjectDelayedEvaluator : public Evaluator
{
public:
    EvaluationJob *startEvaluation(const QString &input, QObject *parent) override;

    QList<QPointer<EvaluationJob>> jobs;
    int cancelled = 0;
};

struct ObjectDialogPlan
{
    QString newPath = "new.txt";
    multidocument::ObjectType newType = multidocument::ObjectType::Text;
    QString input;
    QStringList files;
    multidocument::ConflictAction conflict = multidocument::ConflictAction::Cancel;
    QMessageBox::StandardButton closeAnswer = QMessageBox::Cancel;
    bool cancelFile = false;
    bool cancelInput = false;
    bool cancelNew = false;
    int fileDialogs = 0;
    int conflicts = 0;
    int warnings = 0;
};

class MultiDocumentEditorTests : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDirectory;
    QString python;

    static QAction *action(QObject &owner, const char *name);

    static QTabWidget *tabs(MainWindow &window);

    static MultiDocumentEditor *newDocument(MainWindow &window);

    static QByteArray snapshot(MultiDocumentEditor &editor);

    static bool writeFile(const QString &path, const QByteArray &data);

    static QByteArray readFile(const QString &path);

    static QByteArray png(const QColor &color);

    static void insert(Editor &editor, const QString &text);

    static void replaceText(Editor &editor, const QString &text);

    static void evaluate(Editor &editor, const QString &marker);

    static void respond(const std::function<void()> &operation, ObjectDialogPlan &plan);

    static QString addObject(
        MultiDocumentEditor &editor,
        const QString &path,
        multidocument::ObjectType type,
        const QByteArray &data);

    static Editor *openText(MultiDocumentEditor &editor, const QString &id);

    static QString writeMacro(const QString &directory);

private slots:
    void plainFactoryAndFileHistory();

    void plainDisplayRestore();

    void initTestCase();

    void init();

    void attachmentPreservesDocument();

    void switchingAndGlobalActions();

    void scrollAndFileUndo();

    void cancelledDialogs_data();

    void cancelledDialogs();

    void invalidActionReportsPath();

    void createAndUndo_data();

    void createAndUndo();

    void importConflict_data();

    void importConflict();

    void renameAndRoles();

    void exportAndPreservation();

    void imageReplacementAndAudio();

    void invalidSource_data();

    void invalidSource();

    void evaluationLifecycle_data();

    void evaluationLifecycle();

    void sharedArithmeticEnvironment();

    void sharedMacroService();

    void macroInvalidation_data();

    void macroInvalidation();

    void cancelBeforeClose();

    void fileBranchReleasesViews();

    void contextMenuAndScreenshots();
};
