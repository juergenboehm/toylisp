#pragma once

#include "multidocument/documentobject.h"
#include <functional>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QtTest>

class QAction;
class Editor;
class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
#include "multidocument/overallview.h"
using multidocument::OverallView;

struct AcceptanceDialogPlan
{
    QStringList files;
    QString path;
    multidocument::ObjectType type = multidocument::ObjectType::Text;
    QMessageBox::StandardButton answer = QMessageBox::Cancel;
    int conflicts = 0;
    int unexpected = 0;
};

class MultiDocumentAcceptanceTests : public QObject
{
    Q_OBJECT

private:
    static QAction *action(QObject &owner, const char *name);

    static QByteArray read(const QString &path);

    static bool write(const QString &path, const QByteArray &data);

    static bool stageFiles(const QString &directory);

    static void respond(const std::function<void()> &operation, AcceptanceDialogPlan &plan);

    static multidocument::ObjectMetadata object(MultiDocumentEditor &editor, const QString &path);

    static void selectFile(MultiDocumentEditor &editor, const QString &id);

    static Editor *source(MultiDocumentEditor &editor, const QString &id);

    static void replaceText(Editor &editor, const QString &text);

    static void appendText(Editor &editor, const QString &text);

    static void evaluate(Editor &editor, const QString &marker);

    static OverallView *currentView(MultiDocumentEditor &editor);

    static void follow(MultiDocumentEditor &editor, const QString &label);

    static QByteArray snapshot(MultiDocumentEditor &editor);

    static bool screenshot(MainWindow &window, const QString &name);

    QTemporaryDir settingsDirectory;
    QString python;

private slots:
    void initTestCase();

    void init();

    void completeWorkflow_data();

    void completeWorkflow();

    void neutralToyLispInterchange_data();

    void neutralToyLispInterchange();
};
