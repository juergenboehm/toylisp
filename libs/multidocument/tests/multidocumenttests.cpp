#include "multidocumenttests.h"

#include "multidocument/documentlimits.h"
#include "multidocument/internalpath.h"
#include "multidocument/multidocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>
#include <QtTest>

using namespace multidocument;

QJsonObject MultiDocumentTests::validManifestJson()
{
    const MultiDocument document;
    QByteArray json;
    QString error;
    if (!document.manifest().toJson(json, error))
        qFatal("Cannot create manifest fixture: %s", qPrintable(error));

    return QJsonDocument::fromJson(json).object();
}

void MultiDocumentTests::newDocument()
{
    const MultiDocument document;
    QString error = QStringLiteral("old error");
    QVERIFY2(document.validate(error), qPrintable(error));
    QVERIFY(error.isEmpty());
    QCOMPARE(document.objects().size(), 2);
    QVERIFY(document.objectAtPath(QStringLiteral("main.txt")));
    QVERIFY(document.objectAtPath(QStringLiteral("style.css")));
    QCOMPARE(document.object(document.mainObjectId())->metadata.path, QStringLiteral("main.txt"));
    QCOMPARE(document.object(document.mainObjectId())->metadata.type, ObjectType::Text);
    QCOMPARE(document.object(document.mainObjectId())->data, QByteArray());
    QCOMPARE(document.object(document.styleSheetObjectId())->metadata.type, ObjectType::Css);
    QCOMPARE(
        document.object(document.styleSheetObjectId())->data,
        QByteArray(
            "body { font-family: sans-serif; }\n"
            "p { margin-top: 6px; margin-bottom: 6px; }\n"));
    QVERIFY(document.id() != document.mainObjectId());
    QVERIFY(document.mainObjectId() != document.styleSheetObjectId());
    QVERIFY(document.id() != MultiDocument().id());
    QVERIFY(!document.object(QStringLiteral("missing")));
    QVERIFY(!document.objectAtPath(QStringLiteral("missing")));
}

void MultiDocumentTests::documentTemplates()
{
    const DocumentTemplate initial{
        {{"pages/home.html", ObjectType::Html, "<h1>New</h1>"},
         {"theme.css", ObjectType::Css, "p { color: red; }"},
         {"media/data.bin", ObjectType::Binary, QByteArray("a\0b", 3)}},
        "pages/home.html",
        "theme.css"};
    MultiDocument first, second;
    QString error;
    QVERIFY(MultiDocument::create(initial, first, error));
    QVERIFY(MultiDocument::create(initial, second, error));
    QVERIFY(first.id() != second.id());
    QCOMPARE(first.objects().size(), initial.objects.size());
    for (int i = 0; i < first.objects().size(); ++i) {
        QCOMPARE(first.objects()[i].metadata.path, initial.objects[i].path);
        QCOMPARE(first.objects()[i].metadata.type, initial.objects[i].type);
        QCOMPARE(first.objects()[i].data, initial.objects[i].data);
        QVERIFY(first.objects()[i].metadata.id != second.objects()[i].metadata.id);
    }
    QCOMPARE(first.object(first.mainObjectId())->metadata.path, initial.mainPath);
    QCOMPARE(first.object(first.styleSheetObjectId())->metadata.path, initial.styleSheetPath);
    const DocumentTemplate empty;
    QVERIFY(MultiDocument::create(empty, second, error));
    QVERIFY(second.objects().isEmpty());
    QVERIFY(second.validate(error));
}

void MultiDocumentTests::invalidTemplates_data()
{
    QTest::addColumn<int>("kind");
    QTest::newRow("missing-main") << 0;
    QTest::newRow("missing-css") << 1;
    QTest::newRow("wrong-main-type") << 2;
    QTest::newRow("wrong-css-type") << 3;
    QTest::newRow("duplicate-path") << 4;
    QTest::newRow("parent-path") << 5;
    QTest::newRow("reserved-path") << 6;
}

void MultiDocumentTests::invalidTemplates()
{
    QFETCH(int, kind);
    auto initial = MultiDocument::plainTextTemplate();
    switch (kind) {
    case 0:
        initial.mainPath = "missing.txt";
        break;
    case 1:
        initial.styleSheetPath = "missing.css";
        break;
    case 2:
        initial.objects[0].type = ObjectType::Image;
        break;
    case 3:
        initial.objects[1].type = ObjectType::Text;
        break;
    case 4:
        initial.objects.append(initial.objects.first());
        break;
    case 5:
        initial.objects.append({"../escape.txt", ObjectType::Text, "x"});
        break;
    case 6:
        initial.objects.append({"manifest.json", ObjectType::Text, "x"});
        break;
    }
    MultiDocument output;
    const auto id = output.id();
    const auto main = output.mainObjectId();
    const auto css = output.object(output.styleSheetObjectId())->data;
    QString error;
    QVERIFY(!MultiDocument::create(initial, output, error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(output.id(), id);
    QCOMPARE(output.mainObjectId(), main);
    QCOMPARE(output.object(output.styleSheetObjectId())->data, css);
    QCOMPARE(output.objects().size(), 2);
}

void MultiDocumentTests::objectsAndSelections()
{
    MultiDocument document;
    const auto documentId = document.id();
    const auto originalMainId = document.mainObjectId();
    const auto originalStyleId = document.styleSheetObjectId();
    const auto text = QStringLiteral("धर्म dharma\nअर्जुन उवाच\n").toUtf8();
    QString textId;
    QString htmlId;
    QString error;
    QVERIFY2(
        document.addObject(QStringLiteral("kapitel/आरम्भ.txt"), ObjectType::Text, text, textId, error),
        qPrintable(error));
    QVERIFY(document.addObject(
        QStringLiteral("kapitel/start.html"), ObjectType::Html, "<h1>Start</h1>", htmlId, error));
    QVERIFY(document.renameObject(textId, QStringLiteral("texte/Vers 1.txt"), error));
    QCOMPARE(document.id(), documentId);
    QCOMPARE(document.object(textId)->metadata.path, QStringLiteral("texte/Vers 1.txt"));
    QCOMPARE(document.object(textId)->data, text);
    QVERIFY(!document.objectAtPath(QStringLiteral("kapitel/आरम्भ.txt")));

    QVERIFY(document.setMainObjectId(textId, error));
    QCOMPARE(document.object(textId)->data, text);
    QVERIFY(document.setMainObjectId(htmlId, error));
    QCOMPARE(document.mainObjectId(), htmlId);
    QVERIFY(!document.setMainObjectId(originalStyleId, error));
    QCOMPARE(document.mainObjectId(), htmlId);
    QVERIFY(!document.setStyleSheetObjectId(textId, error));
    QCOMPARE(document.styleSheetObjectId(), originalStyleId);

    QVERIFY(document.renameObject(originalMainId, QStringLiteral("notizen.txt"), error));
    QCOMPARE(document.object(originalMainId)->metadata.path, QStringLiteral("notizen.txt"));
    QVERIFY(document.setMainObjectId({}, error));
    QVERIFY(document.setStyleSheetObjectId({}, error));
    QVERIFY(document.mainObjectId().isEmpty());
    QVERIFY(document.styleSheetObjectId().isEmpty());
    QVERIFY(document.validate(error));
}

void MultiDocumentTests::rejectedMutationsPreserveState()
{
    MultiDocument document;
    QString objectId;
    QString error;
    const QByteArray content("bytes\0with\0nulls", 16);
    QVERIFY(document.addObject(
        QStringLiteral("data/item.bin"), ObjectType::Binary, content, objectId, error));
    QByteArray before;
    QVERIFY(document.manifest().toJson(before, error));
    QString failedId = QStringLiteral("unchanged");
    QVERIFY(!document.addObject(
        QStringLiteral("main.txt"), ObjectType::Text, "replacement", failedId, error));
    QCOMPARE(failedId, QStringLiteral("unchanged"));
    QVERIFY(!error.isEmpty());
    QVERIFY(!document.addObject(
        QStringLiteral("data"), ObjectType::Binary, "directory collision", failedId, error));
    QVERIFY(!document.addObject(
        QStringLiteral("data/item.bin/child"), ObjectType::Binary, {}, failedId, error));
    QVERIFY(
        !document.addObject(QStringLiteral("manifest.json"), ObjectType::Text, {}, failedId, error));
    QVERIFY(!document.addObject(
        QStringLiteral("bad.bin"), static_cast<ObjectType>(999), {}, failedId, error));
    QVERIFY(!document.renameObject(objectId, QStringLiteral("../outside.bin"), error));
    QVERIFY(!document.renameObject(objectId, QStringLiteral("style.css"), error));
    QVERIFY(!document.renameObject(QStringLiteral("missing"), QStringLiteral("other.txt"), error));
    QVERIFY(!document.setMainObjectId(QStringLiteral("missing"), error));
    QVERIFY(!document.setStyleSheetObjectId(QStringLiteral("missing"), error));

    QByteArray after;
    QVERIFY(document.manifest().toJson(after, error));
    QCOMPARE(after, before);
    QCOMPARE(document.object(objectId)->data, content);
    QCOMPARE(document.objects().size(), 3);
}

void MultiDocumentTests::manifestRoundTrip()
{
    MultiDocument document;
    QString error;
    QString objectId;
    for (const auto type :
         {ObjectType::Html, ObjectType::Image, ObjectType::Audio, ObjectType::Binary}) {
        QVERIFY(document.addObject(
            objectTypeName(type) + QStringLiteral("/Datei ण"), type, {}, objectId, error));
    }
    const auto original = document.manifest();
    QByteArray json;
    QVERIFY(original.toJson(json, error));
    const auto root = QJsonDocument::fromJson(json).object();
    QCOMPARE(root.value(QStringLiteral("format")).toString(), QStringLiteral("toylisp-multidocument"));
    QCOMPARE(root.value(QStringLiteral("version")).toInt(), 1);
    QCOMPARE(root.value(QStringLiteral("documentId")).toString(), document.id());

    Manifest parsed;
    QVERIFY2(Manifest::fromJson(json, parsed, error), qPrintable(error));
    QCOMPARE(parsed.documentId, original.documentId);
    QCOMPARE(parsed.mainObjectId, original.mainObjectId);
    QCOMPARE(parsed.styleSheetObjectId, original.styleSheetObjectId);
    QCOMPARE(parsed.objects.size(), original.objects.size());
    for (int i = 0; i < parsed.objects.size(); ++i) {
        QCOMPARE(parsed.objects.at(i).id, original.objects.at(i).id);
        QCOMPARE(parsed.objects.at(i).path, original.objects.at(i).path);
        QCOMPARE(parsed.objects.at(i).type, original.objects.at(i).type);
    }
    QByteArray repeated;
    QVERIFY(parsed.toJson(repeated, error));
    QCOMPARE(repeated, json);
}

void MultiDocumentTests::unselectedManifest()
{
    auto original = MultiDocument().manifest();
    original.mainObjectId.clear();
    original.styleSheetObjectId.clear();
    original.objects.clear();
    QByteArray json;
    QString error;
    QVERIFY(original.toJson(json, error));
    const auto root = QJsonDocument::fromJson(json).object();
    QVERIFY(root.value(QStringLiteral("mainObjectId")).isNull());
    QVERIFY(root.value(QStringLiteral("styleSheetObjectId")).isNull());

    Manifest parsed;
    QVERIFY(Manifest::fromJson(json, parsed, error));
    QVERIFY(parsed.objects.isEmpty());
    QVERIFY(parsed.mainObjectId.isEmpty());
    QVERIFY(parsed.styleSheetObjectId.isEmpty());

    MultiDocument unfinished;
    QString addedId;
    QVERIFY(unfinished.addObject(
        QStringLiteral("unfinished.txt"),
        ObjectType::Text,
        "<include href=\"missing.txt\">",
        addedId,
        error));
    QVERIFY(unfinished.manifest().toJson(json, error));
}

void MultiDocumentTests::invalidManifest_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::newRow("invalid-json") << QByteArray("{");
    QTest::newRow("array-root") << QByteArray("[]");
    const auto original = validManifestJson();
    auto add = [](const char *name, const QJsonObject &root) {
        QTest::newRow(name) << QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    for (const auto &field : original.keys()) {
        auto root = original;
        root.remove(field);
        add(qPrintable(QStringLiteral("missing-") + field), root);
    }
    auto root = original;
    root.insert(QStringLiteral("extra"), true);
    add("unknown-root-field", root);
    root = original;
    root.insert(QStringLiteral("format"), QStringLiteral("other"));
    add("wrong-format", root);
    for (const auto &value : {QJsonValue("1"), QJsonValue(2), QJsonValue(1.5), QJsonValue(true)}) {
        root = original;
        root.insert(QStringLiteral("version"), value);
        add(qPrintable(
                QStringLiteral("version-") + value.toVariant().toString()
                + QString::number(value.type())),
            root);
    }
    for (const auto &id :
         {QString(),
          QStringLiteral("not-a-uuid"),
          QStringLiteral("00000000-0000-0000-0000-000000000000"),
          QStringLiteral("AAAAAAAA-AAAA-4AAA-8AAA-AAAAAAAAAAAA")}) {
        root = original;
        root.insert(QStringLiteral("documentId"), id);
        add(qPrintable(QStringLiteral("document-id-") + id), root);
    }
    root = original;
    root.insert(QStringLiteral("documentId"), 1);
    add("document-id-number", root);
    root = original;
    root.insert(QStringLiteral("objects"), QJsonObject());
    add("objects-not-array", root);

    const auto objects = original.value(QStringLiteral("objects")).toArray();
    const auto first = objects.first().toObject();
    auto addEntry = [&](const char *name, const QJsonValue &entry) {
        root = original;
        root.insert(QStringLiteral("objects"), QJsonArray{entry, objects.at(1)});
        add(name, root);
    };
    addEntry("object-not-object", "text");
    for (const auto &field : first.keys()) {
        auto entry = first;
        entry.remove(field);
        addEntry(qPrintable(QStringLiteral("missing-object-") + field), entry);
        entry = first;
        entry.insert(field, false);
        addEntry(qPrintable(QStringLiteral("nonstring-object-") + field), entry);
    }
    auto entry = first;
    entry.insert(QStringLiteral("extra"), "ignored?");
    addEntry("unknown-object-field", entry);
    entry = first;
    entry.insert(QStringLiteral("type"), "unknown");
    addEntry("unknown-object-type", entry);
    entry = first;
    entry.insert(QStringLiteral("id"), "invalid");
    addEntry("invalid-object-id", entry);
    entry = first;
    entry.insert(QStringLiteral("id"), objects.at(1).toObject().value(QStringLiteral("id")));
    addEntry("duplicate-object-id", entry);
    for (const auto &path :
         {QStringLiteral("style.css"),
          QStringLiteral("manifest.json"),
          QStringLiteral("/absolute.txt"),
          QStringLiteral("a/../alias.txt")}) {
        entry = first;
        entry.insert(QStringLiteral("path"), path);
        addEntry(qPrintable(QStringLiteral("object-path-") + path), entry);
    }
    for (const auto &field :
         {QStringLiteral("mainObjectId"), QStringLiteral("styleSheetObjectId")}) {
        for (const auto &value :
             {QJsonValue(""), QJsonValue(1), QJsonValue("11111111-1111-4111-8111-111111111111")}) {
            root = original;
            root.insert(field, value);
            add(qPrintable(field + QStringLiteral("-invalid-") + value.toVariant().toString()),
                root);
        }
    }
    root = original;
    root.insert(QStringLiteral("mainObjectId"), original.value(QStringLiteral("styleSheetObjectId")));
    add("css-as-main", root);
    root = original;
    root.insert(QStringLiteral("styleSheetObjectId"), original.value(QStringLiteral("mainObjectId")));
    add("text-as-css", root);
}

void MultiDocumentTests::invalidManifest()
{
    QFETCH(QByteArray, json);
    Manifest result = MultiDocument().manifest();
    QString error;
    QByteArray before;
    QVERIFY(result.toJson(before, error));
    QVERIFY(!Manifest::fromJson(json, result, error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!error.contains(QStringLiteral("no error"), Qt::CaseInsensitive));
    QByteArray after;
    QVERIFY(result.toJson(after, error));
    QCOMPARE(after, before);
}

void MultiDocumentTests::manifestLimits()
{
    Manifest manifest = MultiDocument().manifest();
    QString error;
    QByteArray json;
    QVERIFY(manifest.toJson(json, error));
    const auto remaining = static_cast<int>(DocumentLimits::maxManifestBytes - json.size());
    json.append(QByteArray(remaining, ' '));
    Manifest parsed;
    QVERIFY(Manifest::fromJson(json, parsed, error));
    json.append(' ');
    QVERIFY(!Manifest::fromJson(json, parsed, error));

    manifest.mainObjectId.clear();
    manifest.styleSheetObjectId.clear();
    manifest.objects.clear();
    for (int i = 0; i < DocumentLimits::maxObjects; ++i) {
        manifest.objects.append(
            {QUuid::createUuid().toString(QUuid::WithoutBraces),
             QStringLiteral("data/%1.bin").arg(i),
             ObjectType::Binary});
    }
    QVERIFY(manifest.toJson(json, error));
    manifest.objects.append(
        {QUuid::createUuid().toString(QUuid::WithoutBraces),
         QStringLiteral("overflow.bin"),
         ObjectType::Binary});
    const QByteArray sentinel("unchanged");
    json = sentinel;
    QVERIFY(!manifest.toJson(json, error));
    QCOMPARE(json, sentinel);
    manifest.objects.resize(1100);
    for (int i = 0; i < manifest.objects.size(); ++i)
        manifest.objects[i].path = QStringLiteral("%1/").arg(i) + QString(1000, QLatin1Char('x'));
    QVERIFY(manifest.validate(error));
    QVERIFY(!manifest.toJson(json, error));
    QCOMPARE(json, sentinel);
}

void MultiDocumentTests::payloadLimits()
{
    MultiDocument document;
    QString objectId;
    QString error;
    {
        const QByteArray oversized(static_cast<int>(DocumentLimits::maxObjectBytes + 1), 'x');
        QVERIFY(!document.addObject(
            QStringLiteral("oversized.bin"), ObjectType::Binary, oversized, objectId, error));
        QCOMPARE(document.objects().size(), 2);
    }
    const QByteArray chunk(static_cast<int>(DocumentLimits::maxObjectBytes), 'x');
    for (int i = 0; i < 3; ++i) {
        QVERIFY(document.addObject(
            QStringLiteral("%1.bin").arg(i), ObjectType::Binary, chunk, objectId, error));
    }
    const QByteArray
        last(static_cast<int>(DocumentLimits::maxTotalBytes - document.totalDataBytes()), 'y');
    QVERIFY(
        document.addObject(QStringLiteral("last.bin"), ObjectType::Binary, last, objectId, error));
    QCOMPARE(document.totalDataBytes(), DocumentLimits::maxTotalBytes);
    QVERIFY(
        !document
             .addObject(QStringLiteral("one-byte.bin"), ObjectType::Binary, "z", objectId, error));
    QCOMPARE(document.totalDataBytes(), DocumentLimits::maxTotalBytes);
    QVERIFY(document.validate(error));
}

void MultiDocumentTests::canonicalPaths_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("valid");
    QTest::newRow("plain") << QStringLiteral("file.txt") << true;
    QTest::newRow("unicode") << QStringLiteral("अध्याय/Vers 1.txt") << true;
    QTest::newRow("case-sensitive") << QStringLiteral("MAIN.txt") << true;
    QTest::newRow("nested-manifest-name") << QStringLiteral("data/manifest.json") << true;
    QTest::newRow("url-characters") << QStringLiteral("data/a#b?c%.txt") << true;
    QTest::newRow("empty") << QString() << false;
    QTest::newRow("absolute") << QStringLiteral("/file.txt") << false;
    QTest::newRow("drive") << QStringLiteral("C:/file.txt") << false;
    QTest::newRow("network") << QStringLiteral("//server/file.txt") << false;
    QTest::newRow("backslash") << QStringLiteral("data\\file.txt") << false;
    QTest::newRow("scheme") << QStringLiteral("file:document.txt") << false;
    QTest::newRow("dot") << QStringLiteral("./file.txt") << false;
    QTest::newRow("parent") << QStringLiteral("data/../file.txt") << false;
    QTest::newRow("root-parent") << QStringLiteral("../file.txt") << false;
    QTest::newRow("empty-component") << QStringLiteral("data//file.txt") << false;
    QTest::newRow("directory") << QStringLiteral("data/") << false;
    QTest::newRow("reserved") << QStringLiteral("manifest.json") << false;
    QTest::newRow("reserved-parent") << QStringLiteral("manifest.json/child") << false;
    QTest::newRow("control") << QStringLiteral("bad\nname") << false;
    QTest::newRow("null") << (QStringLiteral("bad") + QChar(0) + QStringLiteral("name")) << false;
    QTest::newRow("unpaired-surrogate") << QString(QChar(0xd800)) << false;
    QTest::newRow("path-byte-limit")
        << QString(DocumentLimits::maxPathBytes, QLatin1Char('x')) << true;
    QTest::newRow("path-byte-overflow")
        << QString(DocumentLimits::maxPathBytes + 1, QLatin1Char('x')) << false;
    QTest::newRow("unicode-byte-limit") << QString(341, QChar(0x0905)) << true;
    QTest::newRow("unicode-byte-overflow") << QString(342, QChar(0x0905)) << false;
}

void MultiDocumentTests::canonicalPaths()
{
    QFETCH(QString, path);
    QFETCH(bool, valid);
    QString error = QStringLiteral("old error");
    QCOMPARE(InternalPath::validate(path, error), valid);
    QCOMPARE(error.isEmpty(), valid);
}

void MultiDocumentTests::relativePaths_data()
{
    QTest::addColumn<QString>("source");
    QTest::addColumn<QString>("reference");
    QTest::addColumn<QString>("expected");
    QTest::addColumn<bool>("valid");
    QTest::newRow("sibling") << QStringLiteral("chapters/start.txt") << QStringLiteral("next.txt")
                             << QStringLiteral("chapters/next.txt") << true;
    QTest::newRow("parent") << QStringLiteral("chapters/start.txt")
                            << QStringLiteral("../images/tree.png")
                            << QStringLiteral("images/tree.png") << true;
    QTest::newRow("dot") << QStringLiteral("start.txt") << QStringLiteral("./chapters/../next.txt")
                         << QStringLiteral("next.txt") << true;
    QTest::newRow("unicode") << QStringLiteral("अध्याय/प्रथम.txt") << QStringLiteral("चित्र/वृक्ष.png")
                             << QStringLiteral("अध्याय/चित्र/वृक्ष.png") << true;
    QTest::newRow("anchor-path") << QStringLiteral("chapters/start.txt") << QString()
                                 << QStringLiteral("chapters/start.txt") << true;
    QTest::newRow("escape") << QStringLiteral("start.txt") << QStringLiteral("../outside.txt")
                            << QString() << false;
    QTest::newRow("nested-escape")
        << QStringLiteral("a/start.txt") << QStringLiteral("b/../../../outside.txt") << QString()
        << false;
    QTest::newRow("absolute") << QStringLiteral("a/start.txt") << QStringLiteral("/file.txt")
                              << QString() << false;
    QTest::newRow("network") << QStringLiteral("a/start.txt") << QStringLiteral("//host/file.txt")
                             << QString() << false;
    QTest::newRow("drive") << QStringLiteral("a/start.txt") << QStringLiteral("C:/file.txt")
                           << QString() << false;
    QTest::newRow("backslash") << QStringLiteral("a/start.txt") << QStringLiteral("..\\file.txt")
                               << QString() << false;
    QTest::newRow("directory") << QStringLiteral("a/start.txt") << QStringLiteral("../")
                               << QString() << false;
    QTest::newRow("reserved") << QStringLiteral("a/start.txt") << QStringLiteral("../manifest.json")
                              << QString() << false;
    QTest::newRow("invalid-source")
        << QStringLiteral("../start.txt") << QStringLiteral("next.txt") << QString() << false;
}

void MultiDocumentTests::relativePaths()
{
    QFETCH(QString, source);
    QFETCH(QString, reference);
    QFETCH(QString, expected);
    QFETCH(bool, valid);
    QString resolved = QStringLiteral("unchanged");
    QString error;
    QCOMPARE(InternalPath::resolve(source, reference, resolved, error), valid);
    QCOMPARE(error.isEmpty(), valid);
    QCOMPARE(resolved, valid ? expected : QStringLiteral("unchanged"));
}

QTEST_GUILESS_MAIN(MultiDocumentTests)
