#pragma once

#include "multidocument/multidocumentsession.h"
#include <QTest>

class CommitFailureOutput : public multidocument::AtomicOutput
{
public:
    explicit CommitFailureOutput(const QString &path);

    bool open(QString &error) override;

    QIODevice &device() override;

    bool commit(QString &error) override;

    void cancel() override;

private:
    std::unique_ptr<multidocument::AtomicOutput> output;
};

class MultiDocumentSessionTests : public QObject
{
    Q_OBJECT

private:
    static QByteArray snapshot(const multidocument::MultiDocumentSession &session);

    static QTextDocument *text(multidocument::MultiDocumentSession &session, const QString &objectId);

    static void append(QTextDocument *document, const QString &value);

    static QByteArray readFile(const QString &path);

    static bool writeFile(const QString &path, const QByteArray &data);

    static multidocument::ArchiveStore failingStore();

private slots:
    void initialAndNoops();

    void templateSession();

    void createUndoRedo_data();

    void createUndoRedo();

    void batchImport();

    void importConflicts_data();

    void importConflicts();

    void renameOpenObject();

    void renameConflict_data();

    void renameConflict();

    void deleteRetainsTextUndo();

    void replaceRetainsVersions_data();

    void replaceRetainsVersions();

    void selectionHistory();

    void independentBranchesAndLifetime();

    void dirtyAcrossBothHistories();

    void saveFailures_data();

    void saveFailures();

    void exportCurrentDraft();

    void transactionalLoad();

    void saveWhileTextChanges();

    void textBytes_data();

    void textBytes();

    void rejectedActions_data();

    void rejectedActions();

    void appearanceAndDestruction();
};
