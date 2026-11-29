#include "evaluationrenderer.h"

namespace multidocument::render {

QString StoredEvaluationRenderer::normalized(QString text)
{
    text.replace("\r\n", "\n");
    text.replace('\r', '\n');
    text.replace(QChar::LineSeparator, '\n');
    text.replace(QChar::ParagraphSeparator, '\n');
    return text;
}

QString StoredEvaluationRenderer::literal(const QString &text, const QString &classes)
{
    return "<p class=\"" + classes + "\">" + normalized(text).toHtmlEscaped() + "</p>";
}

QString StoredEvaluationRenderer::styleSheet()
{
    return QStringLiteral(
        "p.evaluation-input, p.evaluation-output, p.verse-remainder, p.verse-meaning "
        "{ white-space: pre-wrap; margin-top: 4px; margin-bottom: 6px; }"
        "p.evaluation-input { color: #354a5f; }"
        "span.verse-label { font-weight: 600; }"
        "p.verse-padapatha { font-size: 16pt; }"
        "span.verse-separator { color: #8995a2; }"
        "span.verse-iast { color: #2c5570; }"
        "span.verse-grammar-tags { color: #617388; }"
        "table.verse-dictionary { border: 1px solid #c7cdd2; }"
        "th.verse-dictionary-header { background-color: #edf1f4; text-align: left; }"
        "p.verse-meaning { margin-top: 0px; margin-bottom: 0px; }");
}

bool StoredEvaluationRenderer::isVerse(const QStringList &lines)
{
    bool pada = false;
    for (const auto &line : lines) {
        if (!pada) {
            if (line.trimmed().isEmpty())
                continue;
            if (!line.startsWith(QString::fromUtf8("Padapāṭha:")))
                return false;
            pada = true;
        } else if (line.startsWith("Grammatik:"))
            return true;
    }
    return false;
}

QString StoredEvaluationRenderer::grammarWord(const QString &word)
{
    if (word.endsWith(')')) {
        int depth = 0;
        for (int i = word.size() - 1; i >= 0; --i) {
            if (word[i] == ')')
                ++depth;
            else if (word[i] == '(' && --depth == 0) {
                if (i > 1 && word[i - 1] == ' ') {
                    return "<span class=\"verse-iast\">" + word.left(i - 1).toHtmlEscaped()
                           + "</span> <span class=\"verse-grammar-tags\">"
                           + word.mid(i).toHtmlEscaped() + "</span>";
                }
                break;
            }
        }
    }
    return "<span class=\"verse-grammar-unparsed\">" + word.toHtmlEscaped() + "</span>";
}

QString StoredEvaluationRenderer::horizontal(const QString &line, const QString &prefix, bool grammar)
{
    const auto text = line.mid(prefix.size()).trimmed();
    const auto words = text.split(" | ", Qt::KeepEmptyParts);
    QString html = grammar ? "<p class=\"verse-grammar\">" : "<p class=\"verse-padapatha\">";
    html += "<span class=\"verse-label\">" + prefix.toHtmlEscaped() + "</span> ";
    for (int i = 0; i < words.size(); ++i) {
        if (i)
            html += "<span class=\"verse-separator\"> | </span>";
        html += grammar ? grammarWord(words[i])
                        : "<span class=\"verse-word devanagari\">" + words[i].toHtmlEscaped()
                              + "</span>";
    }
    return html + "</p>";
}

bool StoredEvaluationRenderer::entry(const QString &line, DictionaryRow &row)
{
    if (!line.startsWith("  "))
        return false;
    const auto text = line.trimmed();
    const int opening = text.indexOf(" (");
    if (opening <= 0)
        return false;
    const auto headword = text.left(opening);
    bool devanagari = false;
    for (const auto code : headword.toUcs4())
        devanagari |= QChar::isLetter(code) && QChar::script(code) == QChar::Script_Devanagari;
    if (!devanagari)
        return false;
    int depth = 1;
    for (int i = opening + 2; i < text.size(); ++i) {
        if (text[i] == '(')
            ++depth;
        else if (text[i] == ')' && --depth == 0) {
            if (text.midRef(i + 1, 2) != ": ")
                return false;
            row = {headword, text.mid(opening + 2, i - opening - 2), text.mid(i + 3)};
            return true;
        }
    }
    return false;
}

QString StoredEvaluationRenderer::dictionary(const QVector<DictionaryRow> &rows)
{
    QString html = "<table class=\"verse-dictionary\" cellspacing=\"0\" cellpadding=\"4\">"
                   "<tr><th class=\"verse-dictionary-header\">Stichwort</th>"
                   "<th class=\"verse-dictionary-header\">IAST / Form</th>"
                   "<th class=\"verse-dictionary-header\">Bedeutungen</th></tr>";
    for (const auto &row : rows) {
        html += "<tr><td class=\"verse-headword devanagari\">" + row.headword.toHtmlEscaped()
                + "</td><td class=\"verse-entry-label\"><span class=\"verse-iast\">"
                + row.label.toHtmlEscaped() + "</span></td><td class=\"verse-meaning\">"
                + literal(row.meaning, "verse-meaning") + "</td></tr>";
    }
    return html + "</table>";
}

QString StoredEvaluationRenderer::verse(const QString &output)
{
    const auto lines = normalized(output).split('\n', Qt::KeepEmptyParts);
    QString html;
    QStringList remainder;
    QVector<DictionaryRow> rows;
    bool entries = false;
    const auto flushRows = [&] {
        if (!rows.isEmpty()) {
            html += dictionary(rows);
            rows.clear();
        }
    };
    const auto flushRemainder = [&] {
        if (!remainder.isEmpty()) {
            html += literal(remainder.join('\n'), "verse-remainder");
            remainder.clear();
        }
    };
    for (const auto &line : lines) {
        if (line.startsWith(QString::fromUtf8("Padapāṭha:")) || line.startsWith("Grammatik:")) {
            flushRows();
            flushRemainder();
            const bool grammar = line.startsWith("Grammatik:");
            html += horizontal(
                line,
                grammar ? QStringLiteral("Grammatik:") : QString::fromUtf8("Padapāṭha:"),
                grammar);
            entries = false;
        } else if (
            line == QString::fromUtf8("MW-Einträge:")
            || line == QString::fromUtf8("PWG-Einträge:")) {
            flushRows();
            flushRemainder();
            html += literal(line, "verse-dictionary-heading");
            entries = true;
        } else {
            DictionaryRow row;
            if (entries && entry(line, row)) {
                flushRemainder();
                rows.append(std::move(row));
            } else {
                flushRows();
                remainder.append(line);
                if (line == "Lookup incomplete:")
                    entries = false;
            }
        }
    }
    flushRows();
    flushRemainder();
    return html;
}

QString StoredEvaluationRenderer::render(const StoredEvaluation &evaluation)
{
    QString html = "<div class=\"evaluation\">";
    html += literal(evaluation.input, "evaluation-input");
    html += isVerse(normalized(evaluation.output).split('\n', Qt::KeepEmptyParts))
                ? verse(evaluation.output)
                : literal(evaluation.output, "evaluation-output");
    return html + "</div>";
}

QString StoredEvaluationRenderer::renderVerse(const QString &output)
{
    return "<div class=\"verse-result\">" + verse(output) + "</div>";
}

} // namespace multidocument::render
