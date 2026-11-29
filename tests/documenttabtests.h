#pragma once

#include "evaluators/evaluator.h"
#include "ui/documenttab.h"
#include <functional>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QtTest>

class MainWindow;
class QStackedWidget;
class QTabWidget;

class TabDelayedEvaluator : public Evaluator
{
public:
    EvaluationJob *startEvaluation(const QString &input, QObject *parent) override;

    QList<QPointer<EvaluationJob>> jobs;
    int cancellations = 0;
};

// Contract fixture, not the M05 MultiDocument UI.
class TestDocumentTab : public DocumentTab
{
    Q_OBJECT

public:
    explicit TestDocumentTab(EvaluatorRegistry &registry);

    QString documentPath() const override;

    QString displayName() const override;

    bool isModified() const override;

    bool load(const QString &path, QString &error) override;

    bool save(const QString &path, QString &error) override;

    QString saveDialogTitle() const override;

    Editor *activeEditor() const override;

    QList<Editor *> textEditors() const override;

    Editor *editor(int index) const;

    Editor *addTextEditor();

    void selectEditor(int index);

    void showView();

    void setModified(bool modified);

    void observeAgain(Editor &editor);

    bool failSave = false;
    int saves = 0;
    QByteArray bytes = "whole outer document";

private:
    EvaluatorRegistry &registry;
    QStackedWidget *stack;
    QList<QPointer<Editor>> children;
    QString path;
    bool modified = false;
};

struct TabDialogTrace
{
    int fileDialogs = 0;
    int messages = 0;
    QStringList titles;
};

class DocumentTabTests : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDirectory;
    QString python;

    static QTabWidget *tabs(MainWindow &window);

    static QAction *action(MainWindow &window, const char *name);

    static QByteArray readFile(const QString &path);

    static bool writeFile(const QString &path, const QByteArray &data);

    static void evaluate(Editor &editor);

    static TabDialogTrace driveDialogs(
        const std::function<void()> &operation,
        QMessageBox::StandardButton answer,
        const QString &filePath = {},
        const std::function<void()> &onMessage = {});

private slots:
    void initTestCase();

    void init();

    void textAdapter();

    void mixedTargetsAndActions();

    void saveAs_data();

    void saveAs();

    void duplicateOpenUsesOuterPath();

    void closeMixedTab_data();

    void closeMixedTab();

    void closeAfterTabMove();

    void hiddenEvaluationLifecycle();

    void cancelBeforeClosePrompt();

    void applicationCloseCancelsHiddenWork();

    void applicationCloseAfterTabMove();

    void notificationsAndDynamicEditors();

    void hiddenMacros_data();

    void hiddenMacros();
};
