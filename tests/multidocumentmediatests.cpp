#include "multidocumentmediatests.h"

#include "multidocument/render/imagedecoder.h"
#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "ui/multidocument/imageview.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/overallview.h"
#include <QAction>
#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QLabel>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextImageFormat>
#include <QTreeWidget>

using namespace multidocument;
using namespace multidocument::render;

MultiDocumentEditor *MultiDocumentMediaTests::newDocument(MainWindow &window)
{
    window.findChild<QAction *>("newMultiDocumentAction")->trigger();
    auto *editor = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!editor)
        qFatal("Missing MultiDocument");
    return editor;
}

QString MultiDocumentMediaTests::addObject(
    MultiDocumentEditor &editor, const QString &path, ObjectType type, const QByteArray &data)
{
    QStringList ids;
    QString error;
    if (!editor.documentSession().importObjects({{path, type, data}}, ids, error))
        qFatal("Cannot add object: %s", qPrintable(error));
    return ids.first();
}

QByteArray MultiDocumentMediaTests::png(const QColor &color)
{
    QImage image(96, 64, QImage::Format_ARGB32);
    image.fill(color);
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("Cannot create image fixture");
    return data;
}

QByteArray MultiDocumentMediaTests::svg(const QByteArray &content)
{
    return "<svg xmlns='http://www.w3.org/2000/svg' "
           "xmlns:xlink='http://www.w3.org/1999/xlink' width='96' height='64'>"
           + content + "</svg>";
}

void MultiDocumentMediaTests::embed(MultiDocumentEditor &editor, const QString &path)
{
    QString error;
    auto content = editor.documentSession().objectSession(
        editor.documentSession().manifest().mainObjectId);
    auto *document = content->textDocument(error);
    if (!document)
        qFatal("Cannot open main source");
    QTextCursor cursor(document);
    cursor.select(QTextCursor::Document);
    cursor.insertText("<h1>Image</h1>\n<img src=\"" + path + "\">");
}

ImageView *MultiDocumentMediaTests::currentImage(MultiDocumentEditor &editor)
{
    auto *image = qobject_cast<ImageView *>(
        editor.findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
    if (!image)
        qFatal("Missing image view");
    return image;
}

QColor MultiDocumentMediaTests::color(ImageView &view)
{
    return view.findChild<QLabel *>("multiDocumentImage")
        ->pixmap(Qt::ReturnByValue)
        .toImage()
        .pixelColor(0, 0);
}

QColor MultiDocumentMediaTests::embeddedColor(QTextBrowser &browser)
{
    for (auto block = browser.document()->begin(); block.isValid(); block = block.next()) {
        for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment) {
            const auto format = fragment.fragment().charFormat();
            if (format.isImageFormat())
                return browser.document()
                    ->resource(QTextDocument::ImageResource, QUrl(format.toImageFormat().name()))
                    .value<QImage>()
                    .pixelColor(0, 0);
        }
    }
    qFatal("Missing embedded image");
}

QByteArray MultiDocumentMediaTests::bytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot read file fixture");
    return file.readAll();
}

void MultiDocumentMediaTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
}

void MultiDocumentMediaTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentMediaTests::decodedImageAndBudgets()
{
    const auto data = png(QColor(10, 20, 30, 100));
    DecodedImage decoded;
    Diagnostic error;
    QVERIFY(ImageDecoder::decode(data, {"picture.png"}, decoded, error, 96 * 64));
    QCOMPARE(decoded.image.size(), QSize(96, 64));
    QCOMPARE(decoded.format, QByteArray("png"));
    QCOMPARE(decoded.image.pixelColor(0, 0), QColor(10, 20, 30, 100));
    QCOMPARE(decoded.decodedPixels, qint64(96 * 64));
    const auto previous = decoded.image.cacheKey();
    QVERIFY(!ImageDecoder::decode(data, {"picture.png"}, decoded, error, 96 * 64 - 1));
    QCOMPARE(decoded.image.cacheKey(), previous);
    QCOMPARE(error.source.path, QStringLiteral("picture.png"));
    QVERIFY(error.message.contains("budget"));
    QVERIFY(!ImageDecoder::decode(data, {}, decoded, error, -1));
    QCOMPARE(decoded.image.cacheKey(), previous);
    if (QImageReader::supportedImageFormats().contains("svg")) {
        const auto embedded = svg(
            "<image width='96' height='64' xlink:href='data:image/png;base64," + data.toBase64()
            + "'/>");
        QVERIFY(ImageDecoder::decode(embedded, {}, decoded, error, 2 * 96 * 64));
        QCOMPARE(decoded.decodedPixels, qint64(2 * 96 * 64));
        const auto svgImage = decoded.image.cacheKey();
        QVERIFY(!ImageDecoder::decode(embedded, {}, decoded, error, 2 * 96 * 64 - 1));
        QCOMPARE(decoded.image.cacheKey(), svgImage);
        QVERIFY(error.message.contains("budget"));
    }
}

void MultiDocumentMediaTests::imageFormats_data()
{
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>("supported");
    QTest::addColumn<bool>("needsSvg");
    QTest::newRow("png") << png(Qt::red) << true << false;
    QTest::newRow("unknown") << QByteArray("not image data\0\xff", 17) << false << false;
    QTest::newRow("truncated-png") << png(Qt::red).left(40) << false << false;
    QTest::newRow("self-contained-svg")
        << svg("<rect width='96' height='64' fill='red'/>") << true << true;
    QTest::newRow("svg-local-fragment")
        << svg("<defs><rect id='shape' width='96' height='64' fill='red'/></defs><use "
               "xlink:href='#shape'/>")
        << true << true;
    QTest::newRow("svg-raster-data")
        << svg("<image width='96' height='64' xlink:href='data:image/png;base64,"
               + png(Qt::red).toBase64() + "'/>")
        << true << true;
    QTest::newRow("svg-linked-file")
        << svg("<image width='96' height='64' xlink:href='file:///tmp/private.png'/>") << false
        << true;
    QTest::newRow("svg-linked-http")
        << svg("<image width='96' height='64' xlink:href='https://example.invalid/p.png'/>")
        << false << true;
    QTest::newRow("svg-linked-style")
        << (QByteArray("<?xml-stylesheet href='file:///tmp/private.css'?>")
            + svg("<rect width='96' height='64' fill='red'/>"))
        << false << true;
    QTest::newRow("svg-css-url") << svg(
        "<style>rect { fill: url(file:///tmp/private.svg); }</style><rect width='96' height='64'/>")
                                 << false << true;
    QTest::newRow("svg-dtd")
        << (QByteArray("<!DOCTYPE svg [<!ENTITY content 'external'>]>")
            + svg("<text>&content;</text>"))
        << false << true;
    QTest::newRow("svg-nested-data")
        << svg("<image xlink:href='data:image/svg+xml;base64," + svg("<rect/>").toBase64() + "'/>")
        << false << true;
    QTest::newRow("invalid-svg") << svg("<rect>") << false << true;
    QTest::newRow("compressed-svg") << QByteArray::fromHex("1f8b0800000000000003") << false << true;
    QTest::newRow("image-too-large")
        << QByteArray("<svg xmlns='http://www.w3.org/2000/svg' width='8388609' height='4'/>")
        << false << true;
}

void MultiDocumentMediaTests::imageFormats()
{
    QFETCH(QByteArray, data);
    QFETCH(bool, supported);
    QFETCH(bool, needsSvg);
    if (needsSvg && !QImageReader::supportedImageFormats().contains("svg"))
        QSKIP("The optional Qt SVG image plugin is unavailable");
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto id = addObject(*md, "pictures/test.image", ObjectType::Image, data);
    embed(*md, "pictures/test.image");
    const auto revision = md->documentSession().revision();
    const auto dirty = md->documentSession().isModified();
    const auto history = md->documentSession().undoFileActionText();
    QString error;
    QColor viewed;
    QCOMPARE(md->openObject(id, error), supported);
    if (supported) {
        QVERIFY(error.isEmpty());
        viewed = color(*currentImage(*md));
        QCOMPARE(viewed, QColor(Qt::red));
    } else {
        QVERIFY2(!error.isEmpty(), "Undisplayable image must report a useful error");
        QVERIFY(error.startsWith("pictures/test.image:"));
        QVERIFY(md->findChild<QLabel *>("multiDocumentResourceError")->isVisible());
        QVERIFY(md->findChild<QTreeWidget *>("multiDocumentFiles")->isVisible());
        QCOMPARE(md->selectedObjectId(), id);
    }
    md->showOverallView();
    auto *overall = md->findChild<OverallView *>();
    QCOMPARE(overall->hasSuccessfulBuild(), supported);
    if (supported)
        QCOMPARE(embeddedColor(*overall->browser()), viewed);
    else {
        QVERIFY(!overall->errorMessage().isEmpty());
        QCOMPARE(overall->browser()->toPlainText(), QString());
    }
    QCOMPARE(md->documentSession().revision(), revision);
    QCOMPARE(md->documentSession().isModified(), dirty);
    QCOMPARE(md->documentSession().undoFileActionText(), history);
    QCOMPARE(md->documentSession().objectSession(id)->data(), data);
    QTemporaryDir directory;
    QVERIFY2(
        md->documentSession()
            .exportObject(directory.filePath("image-export"), id, ArchiveStore(), error),
        qPrintable(error));
    QCOMPARE(bytes(directory.filePath("image-export")), data);
}

void MultiDocumentMediaTests::imageReplaceUndoAndRedo()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    const auto red = png(Qt::red);
    const auto blue = png(Qt::blue);
    const auto id = addObject(*md, "pictures/photo.png", ObjectType::Image, red);
    embed(*md, "pictures/photo.png");
    QString error;
    QVERIFY(md->openObject(id, error));
    QPointer<ImageView> original = currentImage(*md);
    QVERIFY(!md->activeEditor());
    md->showOverallView();
    auto *overall = md->findChild<OverallView *>();
    QCOMPARE(embeddedColor(*overall->browser()), QColor(Qt::red));
    QVERIFY(md->openObject(id, error));
    QVERIFY(session.replaceObject(id, ObjectType::Image, blue, error));
    auto *replacement = currentImage(*md);
    QVERIFY(replacement != original.data());
    QCOMPARE(color(*replacement), QColor(Qt::blue));
    QVERIFY(original);
    QCOMPARE(session.manifest().objects.last().id, id);
    QCOMPARE(session.manifest().objects.last().path, QStringLiteral("pictures/photo.png"));
    md->showOverallView();
    QCOMPARE(embeddedColor(*overall->browser()), QColor(Qt::blue));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(embeddedColor(*overall->browser()), QColor(Qt::red));
    QVERIFY(md->openObject(id, error));
    QCOMPARE(currentImage(*md), original.data());
    QCOMPARE(color(*currentImage(*md)), QColor(Qt::red));
    QVERIFY(session.redoFileAction(error));
    QCOMPARE(currentImage(*md), replacement);
    QCOMPARE(color(*currentImage(*md)), QColor(Qt::blue));
    md->showOverallView();
    QCOMPARE(embeddedColor(*overall->browser()), QColor(Qt::blue));
    QCOMPARE(session.objectSession(id)->data(), blue);
}

void MultiDocumentMediaTests::invalidReplacementAndRepair()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    const auto good = png(Qt::red);
    const auto id = addObject(*md, "picture.png", ObjectType::Image, good);
    embed(*md, "picture.png");
    QString error;
    QVERIFY(md->openObject(id, error));
    auto *original = currentImage(*md);
    md->showOverallView();
    auto *overall = md->findChild<OverallView *>();
    auto *lastGood = overall->browser()->document();
    QVERIFY(md->openObject(id, error));
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    const QByteArray corrupt("not an image\0\xff", 14);
    QVERIFY(session.replaceObject(id, ObjectType::Image, corrupt, error));
    QVERIFY(!md->activeEditor());
    auto *problem = md->findChild<QLabel *>("multiDocumentResourceError");
    QVERIFY(problem->isVisible());
    QVERIFY(problem->text().contains("picture.png"));
    QVERIFY(problem->text().contains("image"));
    QCOMPARE(md->selectedObjectId(), id);
    QVERIFY(!diagnostics.isEmpty());
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains("picture.png"));
    md->showOverallView();
    QVERIFY(overall->isStale());
    QVERIFY(!overall->errorMessage().isEmpty());
    QCOMPARE(overall->browser()->document(), lastGood);
    QCOMPARE(embeddedColor(*overall->browser()), QColor(Qt::red));
    QTemporaryDir directory;
    const auto archive = directory.filePath("undisplayable-image.zip");
    QVERIFY(md->save(archive, error));
    MultiDocument saved;
    QVERIFY(ArchiveStore().load(archive, saved, error));
    QCOMPARE(saved.object(id)->data, corrupt);
    QCOMPARE(saved.object(id)->metadata.type, ObjectType::Image);
    QVERIFY(!session.isModified());
    QVERIFY(session.exportObject(directory.filePath("corrupt-copy"), id, ArchiveStore(), error));
    QCOMPARE(bytes(directory.filePath("corrupt-copy")), corrupt);
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QVERIFY(overall->errorMessage().isEmpty());
    QVERIFY(md->openObject(id, error));
    QCOMPARE(currentImage(*md), original);
    QVERIFY(problem->isHidden());
    QCOMPARE(session.objectSession(id)->data(), good);
    QVERIFY(session.isModified());
}

void MultiDocumentMediaTests::imageMetadataAndRetainedState()
{
    MainWindow window;
    window.resize(900, 650);
    window.show();
    auto *md = newDocument(window);
    const auto large = svg("<rect width='1600' height='1200' fill='red'/>")
                           .replace("width='96' height='64'", "width='1600' height='1200'");
    if (!QImageReader::supportedImageFormats().contains("svg"))
        QSKIP("The optional Qt SVG image plugin is unavailable");
    const auto id = addObject(*md, "<original>.svg", ObjectType::Image, large);
    QString error;
    QVERIFY(md->openObject(id, error));
    auto *image = currentImage(*md);
    auto *info = image->findChild<QLabel *>("multiDocumentImageInfo");
    QVERIFY(info->text().contains("<original>.svg"));
    QVERIFY(info->text().contains("1600 × 1200"));
    QCOMPARE(info->textFormat(), Qt::PlainText);
    auto *area = image->findChild<QScrollArea *>();
    QTRY_VERIFY(area->verticalScrollBar()->maximum() > 0);
    area->verticalScrollBar()->setValue(80);
    area->horizontalScrollBar()->setValue(100);
    const auto revision = md->documentSession().revision();
    md->showFiles();
    QVERIFY(md->openObject(id, error));
    QCOMPARE(currentImage(*md), image);
    QCOMPARE(area->verticalScrollBar()->value(), 80);
    QCOMPARE(area->horizontalScrollBar()->value(), 100);
    QCOMPARE(md->documentSession().revision(), revision);
    QVERIFY(md->documentSession().renameObject(id, "images/renamed.svg", error));
    QCOMPARE(currentImage(*md), image);
    QVERIFY(info->text().contains("images/renamed.svg"));
    QVERIFY(!info->text().contains("<original>"));
    QVERIFY(md->documentSession().undoFileAction(error));
    QCOMPARE(currentImage(*md), image);
    QVERIFY(info->text().contains("<original>.svg"));
}

void MultiDocumentMediaTests::opaqueFilesRoundTrip_data()
{
    QTest::addColumn<int>("type");
    QTest::addColumn<QString>("name");
    QTest::newRow("audio") << int(ObjectType::Audio) << "sound.wav";
    QTest::newRow("unknown") << int(ObjectType::Binary) << "payload.bin";
}

void MultiDocumentMediaTests::opaqueFilesRoundTrip()
{
    QFETCH(int, type);
    QFETCH(QString, name);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    QByteArray data("RIFF\0WAVE\xff\xfe\0", 13);
    for (int i = 0; i < 256; ++i)
        data.append(char(i));
    const auto id = addObject(*md, name, ObjectType(type), data);
    QTemporaryDir directory;
    QString error;
    const auto archive = directory.filePath("media.zip");
    QVERIFY2(md->save(archive, error), qPrintable(error));
    const auto savedZip = bytes(archive);
    const auto revision = session.revision();
    QVERIFY(md->openObject(id, error));
    QVERIFY(!md->activeEditor());
    QVERIFY(!session.isModified());
    QCOMPARE(session.revision(), revision);
    QCOMPARE(bytes(archive), savedZip);
    auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
    QVERIFY(files->isVisible());
    QCOMPARE(files->currentItem()->data(0, Qt::UserRole).toString(), id);
    QCOMPARE(files->currentItem()->text(3).toInt(), data.size());
    for (const auto *name :
         {"multiDocumentRenameAction",
          "multiDocumentReplaceAction",
          "multiDocumentDeleteAction",
          "multiDocumentExportAction"})
        QVERIFY(md->findChild<QAction *>(name)->isEnabled());
    for (const auto *name : {"undoAction", "runMacroAction", "cutAction"})
        QVERIFY(!window.findChild<QAction *>(name)->isEnabled());
    QVERIFY(md->findChildren<ImageView *>().isEmpty());
    QVERIFY(session.exportObject(directory.filePath("export"), id, ArchiveStore(), error));
    QCOMPARE(bytes(directory.filePath("export")), data);
    QVERIFY(!session.isModified());
    QVERIFY(session.renameObject(id, "media/renamed", error));
    QCOMPARE(files->currentItem()->text(0), QStringLiteral("media/renamed"));
    QVERIFY(session.replaceObject(id, ObjectType(type), QByteArray("replacement\0\xff", 13), error));
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.objectSession(id)->data(), data);
    QVERIFY(session.removeObject(id, error));
    QVERIFY(!session.objectSession(id));
    QVERIFY(session.undoFileAction(error));
    QCOMPARE(session.objectSession(id)->data(), data);
    QVERIFY(md->save(archive, error));
    MultiDocument loaded;
    QVERIFY(ArchiveStore().load(archive, loaded, error));
    QCOMPARE(loaded.object(id)->data, data);
    QCOMPARE(loaded.object(id)->metadata.type, ObjectType(type));
    QCOMPARE(loaded.object(id)->metadata.path, QStringLiteral("media/renamed"));
    MainWindow reopened;
    QVERIFY(reopened.openDocument(archive, error));
    auto *restored = qobject_cast<MultiDocumentEditor *>(reopened.currentDocumentTab()->widget());
    QVERIFY(restored);
    QVERIFY(restored->openObject(id, error));
    QCOMPARE(restored->documentSession().objectSession(id)->data(), data);
    QVERIFY(restored->documentSession()
                .exportObject(directory.filePath("reexport"), id, ArchiveStore(), error));
    QCOMPARE(bytes(directory.filePath("reexport")), data);
    QVERIFY(!restored->documentSession().isModified());
}

void MultiDocumentMediaTests::discardedImageBranch()
{
    MainWindow window;
    auto *md = newDocument(window);
    const auto id = addObject(*md, "image.png", ObjectType::Image, png(Qt::red));
    QString error;
    QVERIFY(md->openObject(id, error));
    QVERIFY(md->documentSession().replaceObject(id, ObjectType::Image, png(Qt::blue), error));
    QPointer<ImageView> discarded = currentImage(*md);
    QVERIFY(md->documentSession().undoFileAction(error));
    QVERIFY(discarded);
    addObject(*md, "other.bin", ObjectType::Binary, "data");
    QVERIFY(discarded.isNull());
    QCOMPARE(color(*currentImage(*md)), QColor(Qt::red));
}

void MultiDocumentMediaTests::screenshot()
{
    MainWindow window;
    window.resize(1100, 760);
    window.show();
    auto *md = newDocument(window);
    QImage image(480, 280, QImage::Format_ARGB32);
    image.fill(QColor("#f0f4f8"));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#315d7a"), 3));
    painter.drawLine(240, 80, 120, 180);
    painter.drawLine(240, 80, 360, 180);
    painter.setBrush(QColor("#d2e8dc"));
    painter.drawRoundedRect(QRect(175, 30, 130, 70), 10, 10);
    painter.setBrush(QColor("#d5e7f4"));
    painter.drawRoundedRect(QRect(55, 170, 130, 70), 10, 10);
    painter.drawRoundedRect(QRect(295, 170, 130, 70), 10, 10);
    painter.setFont(QFont("DejaVu Sans", 16));
    painter.drawText(QRect(175, 30, 130, 70), Qt::AlignCenter, "Satz");
    painter.drawText(QRect(55, 170, 130, 70), Qt::AlignCenter, "Subjekt");
    painter.drawText(QRect(295, 170, 130, 70), Qt::AlignCenter, "Prädikat");
    painter.end();
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    QVERIFY(image.save(&buffer, "PNG"));
    const auto id = addObject(*md, "images/satz.png", ObjectType::Image, data);
    QString error;
    QVERIFY(md->openObject(id, error));
    QCoreApplication::processEvents();
    QVERIFY(window.grab().save("toylisp-multidocument-image-screenshot.png"));
}

QTEST_MAIN(MultiDocumentMediaTests)
