#pragma once

#include "multidocument/documentobject.h"
#include <QColor>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

#include "multidocument/imageview.h"
using multidocument::ImageView;
class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
class QTextBrowser;

class MultiDocumentMediaTests : public QObject
{
    Q_OBJECT

private:
    static MultiDocumentEditor *newDocument(MainWindow &window);

    static QString addObject(
        MultiDocumentEditor &editor,
        const QString &path,
        multidocument::ObjectType type,
        const QByteArray &data);

    static QByteArray png(const QColor &color);

    static QByteArray svg(const QByteArray &content);

    static void embed(MultiDocumentEditor &editor, const QString &path);

    static ImageView *currentImage(MultiDocumentEditor &editor);

    static QColor color(ImageView &view);

    static QColor embeddedColor(QTextBrowser &browser);

    static QByteArray bytes(const QString &path);

    QTemporaryDir settingsDirectory;

private slots:
    void initTestCase();

    void init();

    void decodedImageAndBudgets();

    void imageFormats_data();

    void imageFormats();

    void imageReplaceUndoAndRedo();

    void invalidReplacementAndRepair();

    void imageMetadataAndRetainedState();

    void opaqueFilesRoundTrip_data();

    void opaqueFilesRoundTrip();

    void discardedImageBranch();

    void screenshot();
};
