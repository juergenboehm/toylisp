#include "evaluationblocks_p.h"

#include "editor/blocks.h"
#include "multidocument/documentlimits.h"
#include "references_p.h"
#include <algorithm>
#include <QTextDocument>

namespace multidocument::render {

QString StoredEvaluationIndex::withoutFinalSeparator(QString text)
{
    if (text.endsWith("\r\n"))
        text.chop(2);
    else if (
        text.endsWith('\n') || text.endsWith('\r') || text.endsWith(QChar::LineSeparator)
        || text.endsWith(QChar::ParagraphSeparator))
        text.chop(1);
    return text;
}

StoredEvaluationIndex::StoredEvaluationIndex(const SourceInput &source)
{
    if ((source.type != ObjectType::Text && source.type != ObjectType::Html)
        || source.text.size() > DocumentLimits::maxObjectBytes)
        return;
    const bool marked = source.text.contains(">>") && source.text.contains("==")
                        && source.text.contains("##");
    const bool verse = source.text.contains(QString::fromUtf8("Padapāṭha:"))
                       && source.text.contains("Grammatik:");
    if (!marked && !verse)
        return;
    QString normalized;
    normalized.reserve(source.text.size());
    QVector<int> gaps;
    for (int i = 0; i < source.text.size(); ++i) {
        auto ch = source.text[i];
        if (ch == '\r') {
            if (i + 1 < source.text.size() && source.text[i + 1] == '\n') {
                gaps.append(normalized.size());
                ++i;
            }
            ch = '\n';
        } else if (ch == QChar::LineSeparator || ch == QChar::ParagraphSeparator)
            ch = '\n';
        normalized += ch;
    }
    const auto originalOffset = [&](int offset) {
        return offset + int(std::lower_bound(gaps.cbegin(), gaps.cend(), offset) - gaps.cbegin());
    };
    const SourceLocations locations(source.text, {source.path});
    QTextDocument document;
    document.setPlainText(normalized);
    QTextBlock start;
    QTextBlock marker;
    for (auto line = document.begin(); line.isValid(); line = line.next()) {
        if (line.text() == ">>") {
            start = line;
            marker = {};
        } else if (start.isValid() && !marker.isValid() && line.text().startsWith("=="))
            marker = line;
        else if (marker.isValid() && line.text() == "##") {
            const auto block = locateBlock(marker);
            if (block.valid && block.hasEndMarker) {
                const int begin = originalOffset(block.inputMarkerStart);
                const int input = originalOffset(block.inputMarkerStart + 3);
                const int evaluation = originalOffset(block.markerStart);
                const int output = originalOffset(block.insertion + 1);
                const int endMarker = originalOffset(block.endMarkerStart);
                auto stored = std::make_shared<StoredEvaluation>();
                stored->input = withoutFinalSeparator(source.text.mid(input, evaluation - input));
                stored->output = withoutFinalSeparator(source.text.mid(output, endMarker - output));
                stored->evaluator = block.evaluator;
                stored->inputSource = locations.at(input, evaluation - input);
                stored->outputSource = locations.at(output, endMarker - output);
                blocks.insert(begin, {originalOffset(block.replacementEnd), std::move(stored)});
            }
            start = marker = {};
        }
    }
    // Selection macros return the same plain verse report without evaluation
    // markers. Recognize only its strong header pair plus a dictionary heading,
    // and never extend beyond the surrounding source paragraph.
    if (verse) {
        for (auto line = document.begin(); line.isValid(); line = line.next()) {
            if (!line.text().startsWith(QString::fromUtf8("Padapāṭha:")) || !line.next().isValid()
                || !line.next().text().startsWith("Grammatik:"))
                continue;
            bool dictionary = false;
            auto last = line.next();
            for (auto next = last.next(); next.isValid(); next = next.next()) {
                const auto text = next.text();
                int hashes = 0;
                while (hashes < text.size() && text[hashes] == '#')
                    ++hashes;
                const bool heading = hashes > 0 && hashes <= 6
                                     && (hashes == text.size() || text[hashes].isSpace());
                if (text.trimmed().isEmpty() || text.startsWith('<') || text == ">>"
                    || text.startsWith("==") || text == "##"
                    || text.startsWith(QString::fromUtf8("Padapāṭha:"))
                    || text.startsWith(QString(3, QChar(0x60))) || text.startsWith("~~~")
                    || heading)
                    break;
                dictionary |= text == QString::fromUtf8("MW-Einträge:")
                              || text == QString::fromUtf8("PWG-Einträge:");
                last = next;
            }
            if (!dictionary)
                continue;
            const int begin = originalOffset(line.position());
            const int end = originalOffset(last.position() + last.text().size());
            auto stored = std::make_shared<StoredEvaluation>();
            stored->output = source.text.mid(begin, end - begin);
            stored->outputSource = locations.at(begin, end - begin);
            blocks.insert(begin, {end, std::move(stored), true});
            line = last;
        }
    }
}

const StoredBlock *StoredEvaluationIndex::at(int offset) const
{
    const auto block = blocks.constFind(offset);
    return block == blocks.constEnd() ? nullptr : &*block;
}

} // namespace multidocument::render
