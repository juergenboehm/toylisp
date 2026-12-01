#pragma once

#include "multidocument/render/composer.h"
#include <QTest>

namespace multidocument {
class MultiDocumentSession;
}

class MultiDocumentRenderTests : public QObject
{
    Q_OBJECT

private:
    static std::unique_ptr<multidocument::render::RenderCandidate> compose(
        const QString &text,
        multidocument::ObjectType type = multidocument::ObjectType::Text,
        const QString &css = {});

    static int countLines(QTextDocument &document);

    static int countIncludes(const QVector<multidocument::render::MarkupNode> &nodes);

    static QByteArray snapshot(const multidocument::MultiDocumentSession &session);

private slots:
    void paragraphs_data();

    void paragraphs();

    void neutralScripts_data();

    void neutralScripts();

    void linesAndWrap();

    void markdownFeatures();

    void literalContexts_data();

    void literalContexts();

    void syntaxErrors_data();

    void syntaxErrors();

    void sourcePositionsAndNesting();

    void ordinaryHtmlAndCss();

    void cssRebuildsAndSourcePreservation();

    void candidateFailurePreservesOutput();

    void pendingResourcesCannotReadHostFiles();

    void snapshotErrors_data();

    void snapshotErrors();

    void languageScreenshot();
};
