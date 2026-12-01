#pragma once

#include "evaluators/evaluator.h"
#include "multidocument/documentobject.h"
#include <functional>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QtTest>

class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
class Editor;

struct DisplayFixture
{
    QString main;
    QString css;
    QString child;
    QString image;
    QString audio;
};

class DisplayCountingEvaluator : public Evaluator
{
public:
    Evaluation evaluate(const QString &input) override;

    int calls = 0;
};

class MultiDocumentDisplayTests : public QObject
{
    Q_OBJECT

private:
    static MultiDocumentEditor *newDocument(MainWindow &window);

    static MultiDocumentEditor *open(MainWindow &window, const QString &path);

    static QString addObject(
        MultiDocumentEditor &editor,
        const QString &path,
        multidocument::ObjectType type,
        const QByteArray &data);

    static DisplayFixture populate(MultiDocumentEditor &editor);

    static QString paragraphs(int count);

    static QByteArray bytes(const QString &path);

    static void setText(MultiDocumentEditor &editor, const QString &id, const QString &text);

    static Editor *source(MultiDocumentEditor &editor, const QString &id);

    static QString key(const QString &path, const QString &id);

    static void respond(
        const std::function<void()> &operation,
        QMessageBox::StandardButton answer,
        bool cancelFile = true);

    QTemporaryDir settingsDirectory;

private slots:
    void initTestCase();

    void init();

    void reopenStates_data();

    void reopenStates();

    void applicationClose();

    void archiveIdentityAndSaveAs();

    void cancelledAndFailedSaveAs();

    void discard_data();

    void discard();

    void cancelledCloseAndApplication();

    void changedObjects_data();

    void changedObjects();

    void corruptSettings_data();

    void corruptSettings();

    void stalePositionsAreClamped();

    void deferredRestoreRespectsNewInput_data();

    void deferredRestoreRespectsNewInput();

    void simpleTabsKeepDefaults();

    void restorationDoesNotRunJobs();

    void settingsFailureDoesNotFailSave();
};
