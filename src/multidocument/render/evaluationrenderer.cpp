#include "evaluationrenderer.h"

namespace multidocument::render {

QString StoredEvaluationRenderer::literal(QString text, const QString &classes)
{
    text.replace("\r\n", "\n");
    text.replace('\r', '\n');
    text.replace(QChar::LineSeparator, '\n');
    text.replace(QChar::ParagraphSeparator, '\n');
    return "<p class=\"" + classes + "\">" + text.toHtmlEscaped() + "</p>";
}

QString StoredEvaluationRenderer::styleSheet()
{
    return "p.evaluation-input, p.evaluation-output "
           "{ white-space: pre-wrap; margin-top: 4px; margin-bottom: 6px; }"
           "p.evaluation-input { color: #354a5f; }";
}

QString StoredEvaluationRenderer::render(
    const StoredEvaluation &evaluation, const EvaluationOutputRenderer *outputRenderer)
{
    const auto formatted = outputRenderer ? outputRenderer->render(evaluation.output)
                                          : std::nullopt;
    return "<div class=\"evaluation\">" + literal(evaluation.input, "evaluation-input")
           + (formatted ? *formatted : literal(evaluation.output, "evaluation-output")) + "</div>";
}

} // namespace multidocument::render
