#pragma once

#include "multidocument/render/evaluationoutputrenderer.h"
#include "multidocument/render/htmlrenderer.h"
#include <QTest>

class ProfileTestClassifier final : public multidocument::render::ParagraphClassifier
{
public:
    QStringList classes(const QString &visibleText) const override;

    mutable QStringList observed;
};

class ProfileTestOutputRenderer final : public multidocument::render::EvaluationOutputRenderer
{
public:
    std::optional<QString> render(const QString &output) const override;
};

class MultiDocumentProfileTests : public QObject
{
    Q_OBJECT

private:
    static multidocument::MultiDocument document(
        const QString &text, multidocument::ObjectType type = multidocument::ObjectType::Text);

    static std::unique_ptr<multidocument::render::RenderResult> render(
        const multidocument::render::Renderer &renderer,
        const multidocument::MultiDocument &snapshot);

    static QString fixture(const QString &name);

private slots:
    void initialPolicy();

    void paragraphPolicy_data();

    void paragraphPolicy();

    void explicitMarkupAndIncludes();

    void storedReports_data();

    void storedReports();

    void bareReportsAndLiteralData_data();

    void bareReportsAndLiteralData();

    void customClassifierAndLifetime();

    void customOutputFormatter();

    void archivePolicyAndSourcePreservation();
};
