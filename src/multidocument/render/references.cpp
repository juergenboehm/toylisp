#include "references_p.h"

#include <algorithm>
#include <QTextDocumentFragment>

namespace multidocument::render {

SourceLocations::SourceLocations(const QString &text, const SourceSpan &source)
    : source(source)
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
    const int line = int(std::upper_bound(lines.cbegin(), lines.cend(), offset) - lines.cbegin())
                     - 1;
    return {
        source.path,
        source.offset + offset,
        length,
        source.line + line,
        line == 0 ? source.column + offset : offset - lines[line] + 1};
}

QString ReferenceText::decodeHtml(const QString &text)
{
    return QTextDocumentFragment::fromHtml(QString(text).replace('<', "&lt;")).toPlainText();
}

QVector<HtmlAttribute> ReferenceText::htmlAttributes(const QString &tag)
{
    QVector<HtmlAttribute> result;
    int next = 1;
    if (next < tag.size() && tag[next] == '/')
        ++next;
    while (next < tag.size() && !tag[next].isSpace() && tag[next] != '>')
        ++next;
    while (next < tag.size()) {
        while (next < tag.size() && tag[next].isSpace())
            ++next;
        const int start = next;
        while (next < tag.size()
               && (tag[next].isLetterOrNumber() || tag[next] == '-' || tag[next] == '_'
                   || tag[next] == ':'))
            ++next;
        if (next == start)
            break;
        const auto name = tag.mid(start, next - start).toLower();
        while (next < tag.size() && tag[next].isSpace())
            ++next;
        if (next == tag.size() || tag[next] != '=')
            continue;
        ++next;
        while (next < tag.size() && tag[next].isSpace())
            ++next;
        HtmlAttribute attribute;
        attribute.name = name;
        attribute.start = next;
        if (next < tag.size() && (tag[next] == '\'' || tag[next] == '"')) {
            const auto quote = tag[next++];
            attribute.valueStart = next;
            while (next < tag.size() && tag[next] != quote)
                ++next;
            attribute.value = decodeHtml(tag.mid(attribute.valueStart, next - attribute.valueStart));
            if (next < tag.size())
                ++next;
        } else {
            attribute.valueStart = next;
            while (next < tag.size() && !tag[next].isSpace() && tag[next] != '>')
                ++next;
            int end = next;
            if (end > attribute.valueStart && tag.midRef(end - 1, 2) == "/>")
                --end;
            attribute.value = decodeHtml(tag.mid(attribute.valueStart, end - attribute.valueStart));
            next = end;
        }
        attribute.end = next;
        result.append(std::move(attribute));
    }
    return result;
}

int ReferenceText::cssEscapeEnd(const QString &text, int start)
{
    int next = start + 1;
    int digits = 0;
    while (
        next < text.size() && digits < 6
        && (text[next].isDigit() || (text[next].toLower() >= 'a' && text[next].toLower() <= 'f'))) {
        ++digits;
        ++next;
    }
    if (digits && next < text.size() && text[next].isSpace()) {
        if (text[next] == '\r' && next + 1 < text.size() && text[next + 1] == '\n')
            ++next;
        return next + 1;
    }
    if (!digits && next < text.size()) {
        if (text[next] == '\r' && next + 1 < text.size() && text[next + 1] == '\n')
            ++next;
        ++next;
    }
    return next;
}

QString ReferenceText::decodeCss(const QString &text)
{
    QString value;
    for (int i = 0; i < text.size();) {
        if (text[i] != '\\') {
            value += text[i++];
            continue;
        }
        const int end = cssEscapeEnd(text, i);
        const auto escape = text.mid(i + 1, end - i - 1);
        bool ok = false;
        const uint code = escape.trimmed().toUInt(&ok, 16);
        if (ok) {
            const uint valid = code && code <= 0x10ffff && !(code >= 0xd800 && code <= 0xdfff)
                                   ? code
                                   : 0xfffd;
            value += QString::fromUcs4(&valid, 1);
        } else if (!escape.startsWith('\n') && !escape.startsWith('\r'))
            value += escape;
        i = end;
    }
    return value;
}

int ReferenceText::cssStringEnd(const QString &text, int start)
{
    const auto quote = text[start];
    int next = start + 1;
    while (next < text.size()) {
        if (text[next] == '\\')
            next = cssEscapeEnd(text, next);
        else if (text[next++] == quote)
            return next;
    }
    return -1;
}

bool ReferenceText::rewriteCss(
    const QString &text,
    const SourceSpan &source,
    const ReferenceTransform &transform,
    QString &output,
    Diagnostic &error)
{
    SourceLocations locations(text, source);
    QString candidate;
    int copied = 0;
    bool import = false;
    for (int next = 0; next < text.size();) {
        if (text.midRef(next, 2) == "/*") {
            const int end = text.indexOf("*/", next + 2);
            next = end < 0 ? text.size() : end + 2;
            continue;
        }
        if (text[next] == ';' || text[next] == '{')
            import = false;
        if (text[next] == '\'' || text[next] == '"') {
            const int end = cssStringEnd(text, next);
            if (end < 0)
                break; // Leave malformed CSS to Qt.
            if (import) {
                QString url;
                if (!transform(
                        ReferenceKind::StyleSheet,
                        decodeCss(text.mid(next + 1, end - next - 2)),
                        locations.at(next + 1, end - next - 2),
                        url,
                        error))
                    return false;
                candidate += text.mid(copied, next - copied) + '"' + url + '"';
                copied = end;
                import = false;
            }
            next = end;
            continue;
        }
        if (text[next] == '@') {
            import = true;
            ++next;
            const int start = next;
            while (next < text.size() && (text[next].isLetter() || text[next] == '\\')) {
                if (text[next] == '\\')
                    next = cssEscapeEnd(text, next);
                else
                    ++next;
            }
            import = decodeCss(text.mid(start, next - start)).compare("import", Qt::CaseInsensitive)
                     == 0;
            continue;
        }
        if (!text[next].isLetter() && text[next] != '\\' && text[next] != '_') {
            ++next;
            continue;
        }
        const int start = next;
        while (next < text.size()
               && (text[next].isLetterOrNumber() || text[next] == '\\' || text[next] == '-'
                   || text[next] == '_')) {
            if (text[next] == '\\')
                next = cssEscapeEnd(text, next);
            else
                ++next;
        }
        const auto identifier = decodeCss(text.mid(start, next - start));
        if (identifier.compare("url", Qt::CaseInsensitive) != 0)
            continue;
        while (next < text.size() && text[next].isSpace())
            ++next;
        if (next == text.size() || text[next] != '(')
            continue;
        ++next;
        while (next < text.size() && text[next].isSpace())
            ++next;
        const int valueStart = next;
        QString value;
        if (next < text.size() && (text[next] == '\'' || text[next] == '"')) {
            const int end = cssStringEnd(text, next);
            if (end < 0)
                break;
            value = decodeCss(text.mid(next + 1, end - next - 2));
            next = end;
        } else {
            while (next < text.size() && text[next] != ')') {
                if (text[next] == '\\')
                    next = cssEscapeEnd(text, next);
                else
                    ++next;
            }
            value = decodeCss(text.mid(valueStart, next - valueStart).trimmed());
        }
        while (next < text.size() && text[next].isSpace())
            ++next;
        if (next == text.size() || text[next] != ')')
            continue;
        QString url;
        if (!transform(
                import ? ReferenceKind::StyleSheet : ReferenceKind::CssAsset,
                value,
                locations.at(valueStart, next - valueStart),
                url,
                error))
            return false;
        candidate += text.mid(copied, start - copied) + "url(\"" + url + "\")";
        copied = ++next;
        import = false;
    }
    candidate += text.mid(copied);
    output = std::move(candidate);
    return true;
}

} // namespace multidocument::render
