#include "sourceparser_p.h"

#include "multidocument/documentlimits.h"
#include <QTextDocumentFragment>

namespace multidocument::render {

SourceScanner::SourceScanner(
    const SourceInput &input, const SourceExtensions &extensions, bool sourceSyntax)
    : input(input)
    , extensions(extensions)
    , locations(input.text, {input.path})
    , sourceSyntax(sourceSyntax)
{}

SourceSpan SourceScanner::span(int start, int end) const
{
    return locations.at(start, end - start);
}

bool SourceScanner::fail(int offset, const QString &message)
{
    diagnostic = {span(offset, offset), message};
    return false;
}

bool SourceScanner::isOwnTag(const QString &name)
{
    return name == "lines" || name == "markdown" || name == "include";
}

int SourceScanner::lineEnd(int start) const
{
    int end = start;
    while (end < input.text.size() && input.text[end] != '\n' && input.text[end] != '\r')
        ++end;
    return end;
}

int SourceScanner::markdownMarker(int start, bool list) const
{
    int next = start;
    const int end = lineEnd(start);
    while (next < end) {
        const int spaces = next;
        while (next < end && input.text[next] == ' ')
            ++next;
        if (next - spaces >= 4 || (next < end && input.text[next] == '\t'))
            return -1;
        if (next == end || input.text[next] != '>')
            break;
        ++next;
        if (next < end && input.text[next] == ' ')
            ++next;
    }
    if (!list || next == end)
        return next;
    int markerEnd = next;
    if (QString("-+*").contains(input.text[next]))
        ++markerEnd;
    else {
        while (markerEnd < end && input.text[markerEnd].isDigit() && markerEnd - next < 9)
            ++markerEnd;
        if (markerEnd > next && markerEnd < end
            && (input.text[markerEnd] == '.' || input.text[markerEnd] == ')'))
            ++markerEnd;
        else
            markerEnd = next;
    }
    if (markerEnd > next && markerEnd < end && input.text[markerEnd].isSpace()) {
        next = markerEnd;
        while (next < end && input.text[next].isSpace())
            ++next;
    }
    return next;
}

int SourceScanner::markdownCodeEnd(int start) const
{
    const auto &text = input.text;
    const int size = text.size();
    const bool atLineStart = start == 0 || text[start - 1] == '\n' || text[start - 1] == '\r';
    if (atLineStart) {
        const int marker = markdownMarker(start, true);
        // Indented code is protected one line at a time, including tabs.
        if (marker < 0)
            return lineEnd(start);
        if (marker < size && (text[marker] == QChar(0x60) || text[marker] == '~')) {
            const auto fence = text[marker];
            int end = marker;
            while (end < size && text[end] == fence)
                ++end;
            const int count = end - marker;
            if (count >= 3
                && (fence != QChar(0x60) || !text.mid(end, lineEnd(end) - end).contains(fence))) {
                int next = lineEnd(end);
                while (next < size) {
                    if (text[next] == '\r' && next + 1 < size && text[next + 1] == '\n')
                        ++next;
                    const int begin = ++next;
                    const int endLine = lineEnd(begin);
                    const int closing = markdownMarker(begin, false);
                    if (closing < 0) {
                        next = endLine;
                        continue;
                    }
                    int run = closing;
                    while (run < endLine && text[run] == fence)
                        ++run;
                    if (run - closing >= count && text.mid(run, endLine - run).trimmed().isEmpty())
                        return endLine;
                    next = endLine;
                }
                return size;
            }
        }
    }
    if (text[start] != QChar(0x60))
        return start;
    int escapes = 0;
    for (int i = start - 1; i >= 0 && text[i] == '\\'; --i)
        ++escapes;
    if (escapes % 2)
        return start;
    int end = start;
    while (end < size && text[end] == QChar(0x60))
        ++end;
    const int count = end - start;
    for (int next = end; next < size;) {
        if (text[next] != QChar(0x60)) {
            ++next;
            continue;
        }
        int after = next;
        while (after < size && text[after] == QChar(0x60))
            ++after;
        if (after - next == count)
            return after;
        next = after;
    }
    return end; // Skip the whole unmatched run, without protecting its following text.
}

bool SourceScanner::readTag(int start, HtmlToken &token, bool literal) const
{
    const auto &text = input.text;
    if (text[start] != '<')
        return false;
    token = {};
    token.start = start;
    int next = start + 1;
    if (next < text.size() && text[next] == '/') {
        token.closing = true;
        ++next;
    }
    if (next < text.size() && (text[next] == '!' || text[next] == '?')) {
        token.name = "!declaration";
        token.selfClosing = true;
        ++next;
    } else {
        const int nameStart = next;
        if (next >= text.size() || !text[next].isLetter() || text[next].unicode() > 127)
            return false;
        while (next < text.size()
               && (text[next].isLetterOrNumber() || text[next] == '-' || text[next] == ':'))
            ++next;
        token.name = text.mid(nameStart, next - nameStart).toLower();
    }
    token.attributesStart = next;
    QChar quote;
    for (; next < text.size(); ++next) {
        const auto ch = text[next];
        if (!quote.isNull()) {
            if (ch == quote)
                quote = {};
        } else if ((ch == '\'' || ch == '"') && !(literal && isOwnTag(token.name)))
            quote = ch;
        else if (ch == '>') {
            token.end = next + 1;
            token.attributesEnd = next;
            int previous = next - 1;
            while (previous >= token.attributesStart && text[previous].isSpace())
                --previous;
            if (previous >= token.attributesStart && text[previous] == '/') {
                token.selfClosing = true;
                token.attributesEnd = previous;
            }
            token.complete = true;
            return true;
        }
    }
    token.end = text.size();
    token.attributesEnd = token.end;
    return true;
}

bool SourceScanner::readAttributes(const HtmlToken &token, QMap<QString, QString> &attributes)
{
    int next = token.attributesStart;
    const auto &text = input.text;
    while (next < token.attributesEnd) {
        if (!text[next].isSpace())
            return fail(next, "Expected whitespace before an attribute.");
        while (next < token.attributesEnd && text[next].isSpace())
            ++next;
        if (next == token.attributesEnd)
            break;
        const int start = next;
        while (next < token.attributesEnd
               && (text[next].isLetterOrNumber() || text[next] == '-' || text[next] == ':'
                   || text[next] == '_'))
            ++next;
        const auto name = text.mid(start, next - start).toLower();
        if (name.isEmpty() || attributes.contains(name))
            return fail(start, "Invalid or duplicate attribute.");
        while (next < token.attributesEnd && text[next].isSpace())
            ++next;
        if (next == token.attributesEnd || text[next++] != '=')
            return fail(start, "Own-tag attributes require a quoted value.");
        while (next < token.attributesEnd && text[next].isSpace())
            ++next;
        if (next == token.attributesEnd || (text[next] != '"' && text[next] != '\''))
            return fail(start, "Own-tag attributes require a quoted value.");
        const auto quote = text[next++];
        const int valueStart = next;
        while (next < token.attributesEnd && text[next] != quote)
            ++next;
        if (next == token.attributesEnd)
            return fail(start, "Unterminated attribute value.");
        // Only attribute text is decoded; it cannot create markup or resource requests.
        const auto value = QTextDocumentFragment::fromHtml(
                               text.mid(valueStart, next - valueStart).replace('<', "&lt;"))
                               .toPlainText();
        attributes.insert(name, value);
        ++next;
    }
    return true;
}

void SourceScanner::appendText(QVector<MarkupNode> &nodes, int start, int end)
{
    if (end == start)
        return;
    MarkupNode node;
    node.source = span(start, end);
    node.text = input.text.mid(start, end - start);
    nodes.append(std::move(node));
    ++nodeCount;
}

bool SourceScanner::scanExtension(
    QVector<MarkupNode> &nodes, int &textStart, const QString &endTag, bool &matched)
{
    matched = false;
    for (const auto &reader : readers) {
        SourceExtensionMatch match;
        Diagnostic error;
        const auto status = reader->match({position, endTag}, match, error);
        if (status == SourceMatchStatus::Error || !error.message.isEmpty()) {
            diagnostic = error;
            if (diagnostic.source.path.isEmpty())
                diagnostic.source = span(position, position);
            if (diagnostic.message.isEmpty())
                diagnostic.message = "A source extension failed.";
            return false;
        }
        if (status == SourceMatchStatus::NoMatch)
            continue;
        if (status != SourceMatchStatus::Matched || !match.content || match.end <= position
            || match.end > input.text.size())
            return fail(position, "A source extension returned an invalid range or content.");
        appendText(nodes, textStart, position);
        MarkupNode node;
        node.kind = MarkupNode::Kind::Extension;
        node.source = span(position, match.end);
        node.extension = std::move(match.content);
        nodes.append(std::move(node));
        ++nodeCount;
        position = textStart = match.end;
        matched = true;
        return true;
    }
    return true;
}

bool SourceScanner::scan(QVector<MarkupNode> &nodes, const QString &endTag, int opening, int depth)
{
    if (depth > 64)
        return fail(opening, "Own-tag nesting exceeds 64 levels.");
    QStringList literals;
    QString rawElement;
    int textStart = position;
    const auto &text = input.text;
    while (position < text.size()) {
        if (nodeCount > 250000)
            return fail(position, "Source markup exceeds the node limit.");
        if (endTag == "markdown" && literals.isEmpty() && rawElement.isEmpty()) {
            const int codeEnd = markdownCodeEnd(position);
            if (codeEnd > position) {
                position = codeEnd;
                continue;
            }
        }
        if (text[position] != '<' && literals.isEmpty() && rawElement.isEmpty()
            && !readers.empty()) {
            bool matched = false;
            if (!scanExtension(nodes, textStart, endTag, matched))
                return false;
            if (matched)
                continue;
        }
        if (text[position] != '<') {
            ++position;
            continue;
        }
        if (text.midRef(position, 4) == "<!--" && rawElement.isEmpty()) {
            appendText(nodes, textStart, position);
            const int close = text.indexOf("-->", position + 4);
            MarkupNode node;
            const int end = close < 0 ? text.size() : close + 3;
            node.kind = MarkupNode::Kind::Html;
            node.text = text.mid(position, end - position);
            node.source = span(position, end);
            nodes.append(std::move(node));
            ++nodeCount;
            position = textStart = end;
            continue;
        }
        HtmlToken token;
        if (!readTag(position, token, !literals.isEmpty())) {
            ++position;
            continue;
        }
        if (!rawElement.isEmpty() && !(token.closing && token.name == rawElement)) {
            ++position;
            continue;
        }
        if (!literals.isEmpty() && isOwnTag(token.name)) {
            const auto closing
                = text.indexOf("</" + literals.last(), position + 1, Qt::CaseInsensitive);
            if (closing >= 0 && closing < token.end)
                token.end = closing;
        }
        appendText(nodes, textStart, position);
        const bool knownOwn = isOwnTag(token.name);
        const bool own = sourceSyntax && knownOwn;
        if (own && literals.isEmpty()) {
            if (!token.complete)
                return fail(position, "Unterminated <" + token.name + "> tag.");
            if (token.closing) {
                if (token.name != endTag)
                    return fail(position, "Unexpected </" + token.name + ">.");
                if (!text.mid(token.attributesStart, token.attributesEnd - token.attributesStart)
                         .trimmed()
                         .isEmpty()
                    || token.selfClosing)
                    return fail(position, "A closing own tag cannot have attributes.");
                position = token.end;
                return true;
            }
            MarkupNode node;
            node.source = span(position, token.end);
            node.kind = token.name == "lines"      ? MarkupNode::Kind::Lines
                        : token.name == "markdown" ? MarkupNode::Kind::Markdown
                                                   : MarkupNode::Kind::Include;
            if (!readAttributes(token, node.attributes))
                return false;
            if (token.name == "include") {
                if (node.attributes.value("href").trimmed().isEmpty())
                    return fail(position, "<include> requires a non-empty href attribute.");
            } else if (token.selfClosing)
                return fail(position, "<" + token.name + "> requires an end tag.");
            position = token.end;
            if (node.kind != MarkupNode::Kind::Include) {
                if (!scan(node.children, token.name, node.source.offset, depth + 1))
                    return false;
                node.source.length = position - node.source.offset;
            }
            nodes.append(std::move(node));
            ++nodeCount;
            textStart = position;
            continue;
        }
        MarkupNode node;
        node.kind = knownOwn && !literals.isEmpty() ? MarkupNode::Kind::Literal
                                                    : MarkupNode::Kind::Html;
        node.source = span(position, token.end);
        node.text = text.mid(position, token.end - position);
        node.tagName = token.name;
        node.closing = token.closing;
        node.selfClosing = token.selfClosing;
        nodes.append(std::move(node));
        ++nodeCount;
        if (token.name == "pre" || token.name == "code") {
            if (token.closing) {
                const int match = literals.lastIndexOf(token.name);
                if (match >= 0)
                    literals = literals.mid(0, match);
            } else if (!token.selfClosing)
                literals.append(token.name);
        }
        if (token.name == "style" || token.name == "script" || token.name == "title"
            || token.name == "textarea")
            rawElement = token.closing || token.selfClosing ? QString() : token.name;
        position = textStart = token.end;
    }
    appendText(nodes, textStart, position);
    return endTag.isEmpty() || fail(opening, "Missing </" + endTag + ">.");
}

bool SourceScanner::parse(ParsedSource &output, Diagnostic &error)
{
    error = {};
    if (input.type != ObjectType::Text && input.type != ObjectType::Html) {
        error = {span(0, 0), "Only text and HTML objects can be composed."};
        return false;
    }
    if (input.text.size() > DocumentLimits::maxObjectBytes) {
        error = {span(0, 0), "Source text exceeds the composition limit."};
        return false;
    }
    for (const auto &extension : extensions) {
        if (!extension) {
            error = {span(0, 0), "A source extension is null."};
            return false;
        }
        auto reader = extension->prepare(input, error);
        if (!reader || !error.message.isEmpty()) {
            if (error.source.path.isEmpty())
                error.source = span(0, 0);
            if (error.message.isEmpty())
                error = {span(0, 0), "A source extension could not prepare its reader."};
            return false;
        }
        readers.push_back(std::move(reader));
    }
    ParsedSource candidate;
    candidate.input = input;
    if (!scan(candidate.nodes, {}, 0, 0)) {
        error = diagnostic;
        return false;
    }
    output = std::move(candidate);
    return true;
}

bool SourceParser::parse(
    const SourceInput &input,
    ParsedSource &output,
    Diagnostic &error,
    const SourceExtensions &extensions)
{
    SourceScanner scanner(input, extensions);
    return scanner.parse(output, error);
}

bool SourceParser::parseHtmlFragment(
    const SourceInput &input, ParsedSource &output, Diagnostic &error)
{
    if (input.type != ObjectType::Html) {
        error = {{input.path}, "Generated HTML fragments require an HTML source."};
        return false;
    }
    SourceScanner scanner(input, {}, false);
    return scanner.parse(output, error);
}

} // namespace multidocument::render
