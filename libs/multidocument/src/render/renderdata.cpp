#include "multidocument/renderdata.h"
#include <algorithm>

namespace multidocument::render {

SourceLocations::SourceLocations(const QString &text, const SourceSpan &source)
    : source(source)
    , textLength(text.size())
{
    lines.append(0);
    for (int i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n')
            ++i;
        if (text[i] == '\r' || text[i] == '\n')
            lines.append(i + 1);
    }
}

SourceSpan SourceLocations::at(int offset, int length) const
{
    offset = qBound(0, offset, textLength);
    length = qBound(0, length, textLength - offset);
    const int line = int(std::upper_bound(lines.cbegin(), lines.cend(), offset) - lines.cbegin())
                     - 1;
    return {
        source.path,
        source.offset + offset,
        length,
        source.line + line,
        line == 0 ? source.column + offset : offset - lines[line] + 1};
}

QString Diagnostic::toString() const
{
    if (message.isEmpty())
        return {};
    return QStringLiteral("%1:%2:%3: %4")
        .arg(source.path)
        .arg(source.line)
        .arg(source.column)
        .arg(message);
}

} // namespace multidocument::render
