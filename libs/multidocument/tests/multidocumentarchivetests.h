#pragma once

#include "multidocument/archivestore.h"
#include <memory>
#include <QTest>

enum class OutputFailure { None, Open, Write, Finalize, Commit, ZeroWrite };

struct OutputState
{
    OutputFailure failure = OutputFailure::None;
    qint64 bytesWritten = 0;
    bool triggered = false;
    bool centralDirectorySeen = false;
    bool commitAttempted = false;
    bool cancelled = false;
};

class FaultDevice : public QIODevice
{
public:
    FaultDevice(QIODevice &base, std::shared_ptr<OutputState> state);

    bool seek(qint64 position) override;

    qint64 pos() const override;

    qint64 size() const override;

protected:
    qint64 readData(char *data, qint64 count) override;

    qint64 writeData(const char *data, qint64 count) override;

private:
    QIODevice &base;
    std::shared_ptr<OutputState> state;
};

class FaultOutput : public multidocument::AtomicOutput
{
public:
    FaultOutput(const QString &path, std::shared_ptr<OutputState> state);

    bool open(QString &error) override;

    QIODevice &device() override;

    bool commit(QString &error) override;

    void cancel() override;

private:
    std::unique_ptr<multidocument::AtomicOutput> base;
    std::shared_ptr<OutputState> state;
    FaultDevice proxy;
};

struct FixtureEntry
{
    QString path;
    QByteArray data;
    quint32 attributes = 0;
};

class MultiDocumentArchiveTests : public QObject
{
    Q_OBJECT

private:
    static multidocument::MultiDocument sampleDocument();

    static QByteArray snapshot(const multidocument::MultiDocument &document);

    static QVector<FixtureEntry> entries(const multidocument::MultiDocument &document);

    static bool writeFixture(const QString &path, const QVector<FixtureEntry> &entries);

    static QByteArray readFile(const QString &path);

    static bool writeFile(const QString &path, const QByteArray &data);

    static int centralEntry(const QByteArray &zip, const QString &name);

private slots:
    void quaZipDependency();

    void roundTrip_data();

    void roundTrip();

    void restoreIsTransactional();

    void invalidArchive_data();

    void invalidArchive();

    void archiveLimits_data();

    void archiveLimits();

    void maximumObjectRoundTrip();

    void saveFailures_data();

    void saveFailures();

    void cancellation();

    void consistentSnapshot();

    void saveAsAndExport();

    void exportFailures_data();

    void exportFailures();

    void independentZipReader();
};
