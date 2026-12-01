#include "multidocumentarchivetests.h"

#include "multidocument/documentlimits.h"
#include <utility>
#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QtEndian>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipnewinfo.h>

using namespace multidocument;

void MultiDocumentArchiveTests::quaZipDependency()
{
    QuaZip archive;
    QCOMPARE(archive.getMode(), QuaZip::mdNotOpen);
    QCOMPARE(
        QByteArray(QCoreApplication::instance()->metaObject()->className()),
        QByteArray("QCoreApplication"));
}

FaultDevice::FaultDevice(QIODevice &base, std::shared_ptr<OutputState> state)
    : base(base)
    , state(std::move(state))
{}

bool FaultDevice::seek(qint64 position)
{
    return base.seek(position) && QIODevice::seek(position);
}

qint64 FaultDevice::pos() const
{
    return base.pos();
}

qint64 FaultDevice::size() const
{
    return base.size();
}

qint64 FaultDevice::readData(char *data, qint64 count)
{
    return base.read(data, count);
}

qint64 FaultDevice::writeData(const char *data, qint64 count)
{
    const bool central
        = QByteArray::fromRawData(data, int(count)).contains(QByteArray("PK\001\002", 4));
    state->centralDirectorySeen |= central;
    if (state->triggered || (state->failure == OutputFailure::Write && state->bytesWritten >= 128)
        || (state->failure == OutputFailure::Finalize && central)
        || state->failure == OutputFailure::ZeroWrite) {
        state->triggered = true;
        setErrorString(QStringLiteral("Injected write failure"));
        return state->failure == OutputFailure::ZeroWrite ? 0 : -1;
    }

    const auto written = base.write(data, count);
    if (written > 0)
        state->bytesWritten += written;
    return written;
}

FaultOutput::FaultOutput(const QString &path, std::shared_ptr<OutputState> state)
    : base(createAtomicOutput(path))
    , state(std::move(state))
    , proxy(base->device(), this->state)
{}

bool FaultOutput::open(QString &error)
{
    if (state->failure == OutputFailure::Open) {
        state->triggered = true;
        error = QStringLiteral("Injected open failure");
        return false;
    }

    return base->open(error) && proxy.open(QIODevice::WriteOnly);
}

QIODevice &FaultOutput::device()
{
    return proxy;
}

bool FaultOutput::commit(QString &error)
{
    state->commitAttempted = true;
    if (state->failure == OutputFailure::Commit) {
        state->triggered = true;
        error = QStringLiteral("Injected commit failure");
        return false;
    }

    return base->commit(error);
}

void FaultOutput::cancel()
{
    state->cancelled = true;
    base->cancel();
}

MultiDocument MultiDocumentArchiveTests::sampleDocument()
{
    MultiDocument document;
    QString id;
    QString error;
    const QVector<FixtureEntry> extra{
        {QString::fromUtf8("संस्कृत/पाठ.txt"), QString::fromUtf8("धर्मः\nशान्तिः\n").toUtf8()},
        {QStringLiteral("chapters/part.html"), QByteArray("<h1>Title</h1><p>Text</p>\r\n")},
        {QStringLiteral("images/pixel.png"),
         QByteArray::fromBase64(
             "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/"
             "x8AAwMCAO+jpusAAAAASUVORK5CYII=")},
        {QStringLiteral("audio/clip.wav"), QByteArray("RIFF\0\1\2test-audio", 17)},
        {QStringLiteral("data/unknown #?%.bin"),
         QByteArray(
             "\0\xff\x80"
             "binary\0end",
             13)}};
    const QVector<ObjectType> types{
        ObjectType::Text, ObjectType::Html, ObjectType::Image, ObjectType::Audio, ObjectType::Binary};
    for (int i = 0; i < extra.size(); ++i) {
        if (!document.addObject(extra[i].path, types[i], extra[i].data, id, error))
            qFatal("Could not create fixture: %s", qPrintable(error));
    }

    QHash<QString, QByteArray> data;
    for (const auto &object : document.objects())
        data.insert(object.metadata.path, object.data);
    data[QStringLiteral("main.txt")] = QString::fromUtf8("संस्कृतम्\r\nIAST: śāntiḥ\r\n\r\n").toUtf8();
    data[QStringLiteral("style.css")] = QByteArray("p { color: #123456; }\n");
    if (!MultiDocument::fromManifest(document.manifest(), data, document, error))
        qFatal("Could not restore fixture: %s", qPrintable(error));
    return document;
}

QByteArray MultiDocumentArchiveTests::snapshot(const MultiDocument &document)
{
    QByteArray json;
    QString error;
    if (!document.manifest().toJson(json, error))
        qFatal("Invalid fixture manifest");
    QByteArray result;
    QDataStream stream(&result, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : document.objects()) {
        stream << quint32(object.data.size());
        stream.writeRawData(object.data.constData(), object.data.size());
    }
    return result;
}

QVector<FixtureEntry> MultiDocumentArchiveTests::entries(const MultiDocument &document)
{
    QByteArray json;
    QString error;
    if (!document.manifest().toJson(json, error))
        qFatal("Invalid fixture manifest");
    QVector<FixtureEntry> result{{QStringLiteral("manifest.json"), json}};
    for (const auto &object : document.objects())
        result.append(FixtureEntry{object.metadata.path, object.data});
    return result;
}

bool MultiDocumentArchiveTests::writeFixture(const QString &path, const QVector<FixtureEntry> &items)
{
    QuaZip archive(path);
    archive.setUtf8Enabled(true);
    archive.setOsCode(3);
    if (!archive.open(QuaZip::mdCreate))
        return false;
    for (const auto &item : items) {
        QuaZipFile entry(&archive);
        QuaZipNewInfo info(item.path);
        info.externalAttr = item.attributes;
        if (!entry.open(QIODevice::WriteOnly, info, nullptr, 0, 0)
            || entry.write(item.data) != item.data.size()) {
            return false;
        }
        entry.close();
        if (entry.getZipError() != ZIP_OK)
            return false;
    }
    archive.close();
    return archive.getZipError() == ZIP_OK;
}

QByteArray MultiDocumentArchiveTests::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Could not read fixture file");
    return file.readAll();
}

bool MultiDocumentArchiveTests::writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

int MultiDocumentArchiveTests::centralEntry(const QByteArray &zip, const QString &name)
{
    int offset = 0;
    while ((offset = zip.indexOf(QByteArray("PK\001\002", 4), offset)) >= 0) {
        const auto length = qFromLittleEndian<quint16>(zip.constData() + offset + 28);
        if (zip.mid(offset + 46, length) == name.toUtf8())
            return offset;
        offset += 4;
    }
    return -1;
}

void MultiDocumentArchiveTests::roundTrip_data()
{
    QTest::addColumn<QString>("kind");
    QTest::newRow("initial-empty-files") << QStringLiteral("initial");
    QTest::newRow("all-types-and-paths") << QStringLiteral("sample");
    QTest::newRow("manifest-only") << QStringLiteral("empty");
}

void MultiDocumentArchiveTests::roundTrip()
{
    QFETCH(QString, kind);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath(QString::fromUtf8("पाठ.zip"));
    auto document = kind == "sample" ? sampleDocument() : MultiDocument();
    ArchiveStore store;
    QString error;
    if (kind == "empty") {
        auto manifest = document.manifest();
        manifest.objects.clear();
        manifest.mainObjectId.clear();
        manifest.styleSheetObjectId.clear();
        QVERIFY2(MultiDocument::fromManifest(manifest, {}, document, error), qPrintable(error));
    } else if (kind == "sample") {
        QString id;
        const auto longestPath = QStringLiteral("data/")
                                 + QString(DocumentLimits::maxPathBytes - 5, 'x');
        QVERIFY2(
            document.addObject(longestPath, ObjectType::Binary, "long path", id, error),
            qPrintable(error));
    }
    QVERIFY2(store.save(path, document, error), qPrintable(error));
    MultiDocument loaded;
    QVERIFY2(store.load(path, loaded, error), qPrintable(error));
    QVERIFY(error.isEmpty());
    QCOMPARE(snapshot(loaded), snapshot(document));
    if (kind == "sample")
        QVERIFY(loaded.objectAtPath(QStringLiteral("main.txt"))->data.contains("\r\n"));
}

void MultiDocumentArchiveTests::restoreIsTransactional()
{
    const auto original = sampleDocument();
    auto target = MultiDocument();
    const auto before = snapshot(target);
    QHash<QString, QByteArray> data;
    for (const auto &object : original.objects())
        data.insert(object.metadata.path, object.data);
    auto missing = data;
    missing.remove(QStringLiteral("main.txt"));
    QString error;
    QVERIFY(!MultiDocument::fromManifest(original.manifest(), missing, target, error));
    QCOMPARE(snapshot(target), before);
    missing.insert(QStringLiteral("unexpected.txt"), QByteArray());
    QVERIFY(!MultiDocument::fromManifest(original.manifest(), missing, target, error));
    QCOMPARE(snapshot(target), before);
    QVERIFY2(MultiDocument::fromManifest(original.manifest(), data, target, error), qPrintable(error));
    QCOMPARE(snapshot(target), snapshot(original));
}

void MultiDocumentArchiveTests::invalidArchive_data()
{
    QTest::addColumn<QString>("kind");
    const QStringList kinds{
        "not-zip",
        "truncated",
        "no-manifest",
        "invalid-manifest",
        "future-version",
        "missing-object",
        "unlisted-object",
        "substituted-object",
        "duplicate-manifest",
        "duplicate-object",
        "alias-path",
        "absolute-path",
        "file-directory-collision",
        "invalid-utf8-name",
        "crc",
        "size-mismatch",
        "encrypted",
        "unsupported-compression",
        "symbolic-link",
        "directory-with-data",
        "empty-directory"};
    for (const auto &kind : kinds)
        QTest::newRow(qPrintable(kind)) << kind;
}

void MultiDocumentArchiveTests::invalidArchive()
{
    QFETCH(QString, kind);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath(QStringLiteral("invalid.zip"));
    auto fixture = entries(sampleDocument());
    if (kind == "no-manifest")
        fixture.removeFirst();
    else if (kind == "invalid-manifest")
        fixture[0].data = QByteArray("{");
    else if (kind == "future-version") {
        auto json = QJsonDocument::fromJson(fixture[0].data).object();
        json.insert(QStringLiteral("version"), 2);
        fixture[0].data = QJsonDocument(json).toJson();
    } else if (kind == "missing-object")
        fixture.removeLast();
    else if (kind == "unlisted-object")
        fixture.append(FixtureEntry{QStringLiteral("unlisted.txt"), QByteArray("unlisted")});
    else if (kind == "substituted-object")
        fixture.last().path = QStringLiteral("substitute.bin");
    else if (kind == "duplicate-manifest")
        fixture.append(fixture.first());
    else if (kind == "duplicate-object")
        fixture.append(fixture.last());
    else if (kind == "alias-path")
        fixture.last().path = QStringLiteral("data/../unknown.bin");
    else if (kind == "absolute-path")
        fixture.last().path = QStringLiteral("/unknown.bin");
    else if (kind == "file-directory-collision")
        fixture.append(FixtureEntry{fixture.last().path + '/', QByteArray()});
    else if (kind == "symbolic-link")
        fixture.last().attributes = quint32(0120777) << 16;
    else if (kind == "directory-with-data")
        fixture.append(FixtureEntry{QStringLiteral("data/"), QByteArray("not empty")});
    else if (kind == "empty-directory")
        fixture.append(FixtureEntry{QStringLiteral("unused/"), QByteArray()});
    QVERIFY(writeFixture(path, fixture));
    auto bytes = readFile(path);
    const auto offset = centralEntry(bytes, fixture.last().path);
    QVERIFY(offset >= 0);
    if (kind == "not-zip")
        bytes = QByteArray("ordinary text");
    else if (kind == "truncated")
        bytes.chop(22);
    else if (kind == "crc") {
        const auto position = bytes.indexOf(fixture.last().data);
        QVERIFY(position >= 0);
        bytes[position] = char(bytes[position] ^ 1);
    } else if (kind == "size-mismatch") {
        qToLittleEndian<quint32>(fixture.last().data.size() + 1, bytes.data() + offset + 24);
    } else if (kind == "encrypted") {
        qToLittleEndian<quint16>(1, bytes.data() + offset + 8);
    } else if (kind == "unsupported-compression") {
        qToLittleEndian<quint16>(12, bytes.data() + offset + 10);
    } else if (kind == "invalid-utf8-name") {
        bytes[offset + 46] = char(0xff);
    }
    QVERIFY(writeFile(path, bytes));
    auto target = sampleDocument();
    QString error;
    QString id;
    QVERIFY(target.addObject("unsaved.txt", ObjectType::Text, "Unsaved", id, error));
    const auto before = snapshot(target);
    QVERIFY2(!ArchiveStore().load(path, target, error), qPrintable(kind));
    QVERIFY(!error.isEmpty());
    QCOMPARE(snapshot(target), before);
    QCOMPARE(readFile(path), bytes);
    if (kind == "invalid-utf8-name")
        QVERIFY(error.contains("UTF-8"));
    if (kind == "crc")
        QVERIFY2(error.contains("verify"), qPrintable(error));
}

void MultiDocumentArchiveTests::archiveLimits_data()
{
    QTest::addColumn<QString>("kind");
    for (const auto &kind :
         QStringList{"manifest", "object", "total", "path", "objects", "directories", "entry-count"})
        QTest::newRow(qPrintable(kind)) << kind;
}

void MultiDocumentArchiveTests::archiveLimits()
{
    QFETCH(QString, kind);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath(QStringLiteral("limit.zip"));
    auto fixture = entries(sampleDocument());
    if (kind == "path")
        fixture.append(FixtureEntry{QString(DocumentLimits::maxPathBytes + 1, 'a'), {}});
    else if (kind == "objects") {
        for (int i = fixture.size(); i <= DocumentLimits::maxObjects + 1; ++i)
            fixture.append(FixtureEntry{QStringLiteral("extra%1").arg(i), {}});
    } else if (kind == "directories") {
        for (int i = 0; i <= DocumentLimits::maxDirectoryEntries; ++i)
            fixture.append(FixtureEntry{QStringLiteral("dir%1/").arg(i), {}});
    }
    QVERIFY(writeFixture(path, fixture));
    auto bytes = readFile(path);
    if (kind == "manifest" || kind == "object") {
        const auto index = kind == "manifest" ? 0 : fixture.size() - 1;
        const auto offset = centralEntry(bytes, fixture[index].path);
        QVERIFY(offset >= 0);
        const auto limit = kind == "manifest" ? DocumentLimits::maxManifestBytes
                                              : DocumentLimits::maxObjectBytes;
        qToLittleEndian<quint32>(limit + 1, bytes.data() + offset + 24);
    } else if (kind == "total") {
        for (int i = 1; i < fixture.size(); ++i) {
            const auto offset = centralEntry(bytes, fixture[i].path);
            QVERIFY(offset >= 0);
            qToLittleEndian<quint32>(DocumentLimits::maxObjectBytes, bytes.data() + offset + 24);
        }
    } else if (kind == "entry-count") {
        const auto offset = bytes.lastIndexOf(QByteArray("PK\005\006", 4));
        QVERIFY(offset >= 0);
        const quint16 count = DocumentLimits::maxObjects + DocumentLimits::maxDirectoryEntries + 2;
        qToLittleEndian(count, bytes.data() + offset + 8);
        qToLittleEndian(count, bytes.data() + offset + 10);
    }
    QVERIFY(writeFile(path, bytes));
    MultiDocument target;
    const auto before = snapshot(target);
    QString error;
    QVERIFY(!ArchiveStore().load(path, target, error));
    QVERIFY2(error.contains("limit") || error.contains("excessive"), qPrintable(error));
    QCOMPARE(snapshot(target), before);
}

void MultiDocumentArchiveTests::maximumObjectRoundTrip()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MultiDocument document;
    QString id;
    QString error;
    const QByteArray data(DocumentLimits::maxObjectBytes, 'x');
    QVERIFY(document.addObject("maximum.bin", ObjectType::Binary, data, id, error));
    ArchiveStore store;
    const auto path = directory.filePath("maximum.zip");
    QVERIFY2(store.save(path, document, error), qPrintable(error));
    MultiDocument loaded;
    QVERIFY2(store.load(path, loaded, error), qPrintable(error));
    QCOMPARE(loaded.object(id)->data, data);
}

void MultiDocumentArchiveTests::saveFailures_data()
{
    QTest::addColumn<int>("failure");
    QTest::newRow("open") << int(OutputFailure::Open);
    QTest::newRow("write") << int(OutputFailure::Write);
    QTest::newRow("finalize") << int(OutputFailure::Finalize);
    QTest::newRow("commit") << int(OutputFailure::Commit);
    QTest::newRow("zero-write") << int(OutputFailure::ZeroWrite);
}

void MultiDocumentArchiveTests::saveFailures()
{
    QFETCH(int, failure);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto document = sampleDocument();
    const auto before = snapshot(document);
    const QByteArray original("Existing file must survive");
    for (const bool existing : {true, false}) {
        const auto path = directory.filePath(existing ? "existing.zip" : "new.zip");
        if (existing)
            QVERIFY(writeFile(path, original));
        auto state = std::make_shared<OutputState>();
        state->failure = OutputFailure(failure);
        ArchiveStore store(
            [state](const QString &name) { return std::make_unique<FaultOutput>(name, state); });
        QString error;
        QVERIFY(!store.save(path, document, error));
        QVERIFY(!error.isEmpty());
        QVERIFY(state->triggered);
        QCOMPARE(state->commitAttempted, state->failure == OutputFailure::Commit);
        if (existing)
            QCOMPARE(readFile(path), original);
        else
            QVERIFY(!QFile::exists(path));
        QCOMPARE(snapshot(document), before);
        QCOMPARE(QDir(directory.path()).entryList(QDir::Files), QStringList{"existing.zip"});
    }
}

void MultiDocumentArchiveTests::cancellation()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("cancel.zip");
    const auto document = sampleDocument();
    const auto before = snapshot(document);
    const QByteArray original("Existing destination");
    QVERIFY(writeFile(path, original));
    auto state = std::make_shared<OutputState>();
    ArchiveStore store(
        [state](const QString &name) { return std::make_unique<FaultOutput>(name, state); });
    QString error;
    QVERIFY(!store.save(path, document, error, [state] { return state->centralDirectorySeen; }));
    QVERIFY(state->centralDirectorySeen);
    QVERIFY(state->cancelled);
    QVERIFY(!state->commitAttempted);
    QCOMPARE(readFile(path), original);
    const auto absent = directory.filePath("absent.zip");
    QVERIFY(!store.save(absent, document, error, [] { return true; }));
    QVERIFY(!QFile::exists(absent));
    QVERIFY2(ArchiveStore().save(path, document, error), qPrintable(error));
    const auto zip = readFile(path);
    MultiDocument target;
    const auto targetBefore = snapshot(target);
    int checks = 0;
    QVERIFY(!store.load(path, target, error, [&checks] { return ++checks > 10; }));
    QVERIFY(checks > 10);
    QCOMPARE(snapshot(target), targetBefore);
    QCOMPARE(readFile(path), zip);
    QCOMPARE(snapshot(document), before);
}

void MultiDocumentArchiveTests::consistentSnapshot()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    auto document = sampleDocument();
    const auto before = snapshot(document);
    const auto objectId = document.mainObjectId();
    bool changed = false;
    const auto modifyDuringOperation = [&] {
        if (!changed) {
            QString error;
            if (!document.renameObject(objectId, "renamed.txt", error))
                qFatal("Could not change fixture during operation");
            changed = true;
        }
        return false;
    };
    ArchiveStore store;
    QString error;
    const auto path = directory.filePath("snapshot.zip");
    QVERIFY2(store.save(path, document, error, modifyDuringOperation), qPrintable(error));
    QVERIFY(changed);
    QCOMPARE(document.object(objectId)->metadata.path, QStringLiteral("renamed.txt"));
    MultiDocument loaded;
    QVERIFY2(store.load(path, loaded, error), qPrintable(error));
    QCOMPARE(snapshot(loaded), before);

    document = sampleDocument();
    const auto exportId = document.mainObjectId();
    const auto exportData = document.object(exportId)->data;
    bool replaced = false;
    QVERIFY2(
        store.exportObject(
            path,
            document,
            exportId,
            error,
            [&] {
                if (!replaced) {
                    document = MultiDocument();
                    replaced = true;
                }
                return false;
            }),
        qPrintable(error));
    QVERIFY(replaced);
    QCOMPARE(readFile(path), exportData);
}

void MultiDocumentArchiveTests::saveAsAndExport()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto document = sampleDocument();
    const auto before = snapshot(document);
    const auto original = directory.filePath("original.zip");
    const auto other = directory.filePath("other.zip");
    ArchiveStore store;
    QString error;
    QVERIFY2(store.save(original, document, error), qPrintable(error));
    const auto bytes = readFile(original);
    QVERIFY2(store.save(other, document, error), qPrintable(error));
    QCOMPARE(readFile(original), bytes);
    MultiDocument loaded;
    QVERIFY2(store.load(other, loaded, error), qPrintable(error));
    QCOMPARE(snapshot(loaded), before);
    QVERIFY(!store.save(directory.filePath("missing/fail.zip"), document, error));
    QCOMPARE(readFile(original), bytes);
    const auto exported = directory.filePath("exported");
    for (const auto &object : document.objects()) {
        QVERIFY2(store.exportObject(exported, document, object.metadata.id, error), qPrintable(error));
        QCOMPARE(readFile(exported), object.data);
        QCOMPARE(snapshot(document), before);
    }
    const auto previousExport = readFile(exported);
    QVERIFY(!store.exportObject(exported, document, "unknown", error));
    QCOMPARE(readFile(exported), previousExport);
    QVERIFY(!store.exportObject(
        directory.filePath("missing/export"), document, document.mainObjectId(), error));
    QVERIFY(!store.load(directory.filePath("absent.zip"), loaded, error));
    QCOMPARE(snapshot(loaded), before);
    QCOMPARE(snapshot(document), before);
}

void MultiDocumentArchiveTests::exportFailures_data()
{
    QTest::addColumn<int>("failure");
    QTest::newRow("open") << int(OutputFailure::Open);
    QTest::newRow("write") << int(OutputFailure::Write);
    QTest::newRow("commit") << int(OutputFailure::Commit);
    QTest::newRow("zero-write") << int(OutputFailure::ZeroWrite);
    QTest::newRow("cancel") << int(OutputFailure::None);
}

void MultiDocumentArchiveTests::exportFailures()
{
    QFETCH(int, failure);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("export");
    const QByteArray original("Existing export");
    QVERIFY(writeFile(path, original));
    MultiDocument document;
    QString id;
    QString error;
    QVERIFY(document.addObject("large.bin", ObjectType::Binary, QByteArray(200000, 'x'), id, error));
    const auto before = snapshot(document);
    auto state = std::make_shared<OutputState>();
    state->failure = OutputFailure(failure);
    ArchiveStore store(
        [state](const QString &name) { return std::make_unique<FaultOutput>(name, state); });
    const auto cancelled = [state] {
        return state->failure == OutputFailure::None && state->bytesWritten > 0;
    };
    QVERIFY(!store.exportObject(path, document, id, error, cancelled));
    QVERIFY(!error.isEmpty());
    QCOMPARE(state->commitAttempted, state->failure == OutputFailure::Commit);
    QCOMPARE(readFile(path), original);
    QCOMPARE(snapshot(document), before);
    QCOMPARE(QDir(directory.path()).entryList(QDir::Files), QStringList{"export"});
}

void MultiDocumentArchiveTests::independentZipReader()
{
#ifndef MULTIDOCUMENT_ARCHIVE_TEST_PYTHON
    QSKIP("Python 3 was not found during configuration.");
#else
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto script = QFINDTESTDATA("fixtures/zipinterop.py");
    QVERIFY(!script.isEmpty());
    const auto document = sampleDocument();
    QJsonObject expected;
    for (const auto &entry : entries(document))
        expected.insert(entry.path, QString::fromLatin1(entry.data.toBase64()));
    const auto expectedPath = directory.filePath("expected.json");
    QVERIFY(writeFile(expectedPath, QJsonDocument(expected).toJson()));
    const auto qtPath = directory.filePath("qt.zip");
    QString error;
    QVERIFY2(ArchiveStore().save(qtPath, document, error), qPrintable(error));
    const auto pythonPath = directory.filePath("python.zip");
    for (const auto &mode : QStringList{"check", "create"}) {
        QProcess process;
        process.start(
            QString::fromUtf8(MULTIDOCUMENT_ARCHIVE_TEST_PYTHON),
            {"-I", "-B", script, mode, mode == "check" ? qtPath : pythonPath, expectedPath});
        QVERIFY(process.waitForFinished(10000));
        const auto diagnostics = process.readAllStandardError();
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        QVERIFY2(process.exitCode() == 0, diagnostics.constData());
    }
    MultiDocument loaded;
    QVERIFY2(ArchiveStore().load(pythonPath, loaded, error), qPrintable(error));
    QCOMPARE(snapshot(loaded), snapshot(document));
#endif
}

QTEST_GUILESS_MAIN(MultiDocumentArchiveTests)
