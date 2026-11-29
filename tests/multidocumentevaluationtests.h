#pragma once

#include "multidocument/render/composer.h"
#include <QTest>

class MultiDocumentEvaluationTests : public QObject
{
    Q_OBJECT

private:
    static std::unique_ptr<multidocument::render::RenderCandidate> compose(
        const QString &source, const QString &css = {});

    static QString fixture(const QString &name);

    static const multidocument::render::MarkupNode *evaluation(
        const QVector<multidocument::render::MarkupNode> &nodes);

private slots:
    void completeBlocks_data();

    void completeBlocks();

    void incompleteAndNextInput();

    void codeContexts_data();

    void codeContexts();

    void producerFixtures_data();

    void producerFixtures();

    void partialAndUnknownLines();

    void literalPayloadAndResources();

    void independentWrappingAndCss();

    void includesAndSessionPreservation();

    void htmlAndMultipleBlocks();

    void longMeaningsAndFailedLookup();

    void bareVerseOutput();

    void renderingProbe();
};
