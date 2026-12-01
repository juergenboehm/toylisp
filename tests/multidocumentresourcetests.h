#pragma once

#include "multidocument/multidocumentsession.h"
#include "multidocument/render/composer.h"
#include <QColor>
#include <QTest>
#include <QTextImageFormat>

class MultiDocumentResourceTests : public QObject
{
    Q_OBJECT

private:
    static multidocument::MultiDocument bundle(
        const QVector<multidocument::ObjectInput> &files,
        const QString &main = "main.txt",
        const QString &style = {});

    static QByteArray png(const QColor &color);

    static std::unique_ptr<multidocument::render::RenderCandidate> render(
        const multidocument::MultiDocument &model);

    static QVector<QTextImageFormat> images(QTextDocument &document);

    static QColor imageColor(QTextDocument &document, const QUrl &url);

    static multidocument::MultiDocument snapshot(const multidocument::MultiDocumentSession &session);

private slots:
    void sourceExtensionsAndResourcePreflight();

    void extensionFailurePreservesCandidate();

    void neutralAndApplicationSyntax();

    void nestedAndRepeatedIncludes();

    void markdownAndLiteralReferences();

    void cycles_data();

    void cycles();

    void missingReferences_data();

    void missingReferences();

    void pathErrors_data();

    void pathErrors();

    void encodedPaths_data();

    void encodedPaths();

    void cssOriginsAndImports();

    void cssImportCycle();

    void includeTypeAndSourceErrors_data();

    void includeTypeAndSourceErrors();

    void lifetimeAndIsolation();

    void rendererAdapterLifetime();

    void sessionEditsAndFileUndo();

    void imageReplaceAndUndo();

    void blockedHostResources();

    void svgResources_data();

    void svgResources();

    void includeDepthAndNonrecursiveLinks();

    void includedReferenceError();

    void actualLayoutAndScreenshot();
};
