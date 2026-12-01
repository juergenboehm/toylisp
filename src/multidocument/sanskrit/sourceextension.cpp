#include "sourceextension_p.h"

#include "multidocument/documentlimits.h"
#include "reportrenderer.h"
#include <algorithm>
#include <QTextBlock>
#include <QTextDocument>

using namespace multidocument;
using namespace multidocument::render;

namespace toylisp {

SanskritReportReader::SanskritReportReader(const SourceInput &source)
    : source(source)
{
    if ((source.type != ObjectType::Text && source.type != ObjectType::Html)
        || source.text.size() > DocumentLimits::maxObjectBytes
        || !source.text.contains(QString::fromUtf8("Padapāṭha:"))
        || !source.text.contains("Grammatik:"))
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
    QTextDocument document;
    document.setPlainText(normalized);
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
                || text.startsWith(QString(3, QChar(0x60))) || text.startsWith("~~~") || heading)
                break;
            dictionary |= text == QString::fromUtf8("MW-Einträge:")
                          || text == QString::fromUtf8("PWG-Einträge:");
            last = next;
        }
        if (!dictionary)
            continue;
        const int begin = originalOffset(line.position());
        const int end = originalOffset(last.position() + last.text().size());
        reportEnds.insert(begin, end);
        line = last;
    }
}

SourceMatchStatus SanskritReportReader::match(
    const SourceExtensionContext &context, SourceExtensionMatch &output, Diagnostic &) const
{
    const auto report = reportEnds.constFind(context.offset);
    if (report == reportEnds.constEnd())
        return SourceMatchStatus::NoMatch;
    int end = *report;
    if (!context.enclosingTag.isEmpty()) {
        const auto closer = "</" + context.enclosingTag;
        int at = source.text.indexOf(closer, context.offset, Qt::CaseInsensitive);
        while (at >= 0 && at < end) {
            const int after = at + closer.size();
            if (after == source.text.size() || source.text[after].isSpace()
                || source.text[after] == '>' || source.text[after] == '/') {
                end = at;
                break;
            }
            at = source.text.indexOf(closer, after, Qt::CaseInsensitive);
        }
    }
    output
        = {end,
           std::make_shared<SanskritReportContent>(
               source.text.mid(context.offset, end - context.offset))};
    return SourceMatchStatus::Matched;
}

SanskritReportContent::SanskritReportContent(QString text)
    : text(std::move(text))
{}

bool SanskritReportContent::render(QString &html, Diagnostic &) const
{
    html = SanskritReportRenderer::renderVerse(text);
    return true;
}

std::unique_ptr<SourceExtensionReader> SanskritSourceExtension::prepare(
    const SourceInput &source, Diagnostic &) const
{
    return std::make_unique<SanskritReportReader>(source);
}

} // namespace toylisp
