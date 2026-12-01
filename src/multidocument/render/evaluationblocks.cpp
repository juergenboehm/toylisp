#include "evaluationblocks_p.h"

#include "editor/blocks.h"
#include "multidocument/documentlimits.h"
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
    if (!marked)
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
}

const StoredBlock *StoredEvaluationIndex::at(int offset) const
{
    const auto block = blocks.constFind(offset);
    return block == blocks.constEnd() ? nullptr : &*block;
}

} // namespace multidocument::render
