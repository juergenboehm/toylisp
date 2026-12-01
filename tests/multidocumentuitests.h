#pragma once

#include "multidocument/archivestore.h"
#include <functional>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QtTest>

class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
class QTabWidget;

class ShellAtomicOutput : public multidocument::AtomicOutput
{
public:
    ShellAtomicOutput(const QString &path, bool failCommit);

    bool open(QString &error) override;

    QIODevice &device() override;

    bool commit(QString &error) override;

    void cancel() override;

private:
    std::unique_ptr<multidocument::AtomicOutput> output;
    bool failCommit;
};

struct ShellDialogTrace
{
    int files = 0;
    int messages = 0;
    QString suffix;
};

class MultiDocumentUiTests : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDirectory;

    static QAction *action(MainWindow &window, const char *name);

    static QTabWidget *tabs(MainWindow &window);

    static MultiDocumentEditor *currentMultiDocument(MainWindow &window);

    static multidocument::MultiDocument fixture();

    static QByteArray snapshot(const multidocument::MultiDocument &document);

    static QByteArray snapshot(const MultiDocumentEditor &editor);

    static QByteArray readFile(const QString &path);

    static bool writeFile(const QString &path, const QByteArray &bytes);

    static bool writeZip(
        const QString &path,
        const multidocument::MultiDocument &document,
        bool omitManifest,
        bool futureVersion,
        bool omitObject);

    static ShellDialogTrace driveDialogs(
        const std::function<void()> &operation,
        QMessageBox::StandardButton answer,
        const QString &filePath = {});

private slots:
    void initTestCase();

    void init();

    void newShellAndScreenshot();

    void saveNew_data();

    void saveNew();

    void ordinaryTextStillWorks();

    void archiveRoundTrip_data();

    void archiveRoundTrip();

    void saveAs_data();

    void saveAs();

    void closeDocument_data();

    void closeDocument();

    void failedOpen_data();

    void failedOpen();

    void emptyArchive();

    void applicationClose();
};
