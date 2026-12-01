#pragma once

#include "multidocument/render/evaluationoutputrenderer.h"
#include <QStringList>

namespace toylisp {

class SanskritReportRenderer final : public multidocument::render::EvaluationOutputRenderer
{
public:
    std::optional<QString> render(const QString &output) const override;

    static QString renderVerse(const QString &output);

    // Low-priority defaults; the document's selected CSS can override them.
    static QString styleSheet();

private:
    struct DictionaryRow
    {
        QString headword;
        QString label;
        QString meaning;
    };

    static QString normalized(QString text);

    static QString literal(const QString &text, const QString &classes);

    static bool isVerse(const QStringList &lines);

    static QString verse(const QString &output);

    static QString horizontal(const QString &line, const QString &prefix, bool grammar);

    static QString grammarWord(const QString &word);

    static bool entry(const QString &line, DictionaryRow &row);

    static QString dictionary(const QVector<DictionaryRow> &rows);
};

} // namespace toylisp
