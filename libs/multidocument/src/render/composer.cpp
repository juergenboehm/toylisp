#include "htmlcomposer_p.h"
#include "packageresolver_p.h"

#include "multidocument/documentlimits.h"
#include <QAbstractTextDocumentLayout>
#include <QTextCodec>
#include <QTextDocumentFragment>
#include <QTextOption>

namespace multidocument::render {
namespace {

QString extensionStyles(const SourceExtensions &extensions)
{
    QString defaults;
    for (const auto &extension : extensions) {
        if (extension)
            defaults += extension->styleSheet() + "\n";
    }
    return defaults;
}

bool buildCandidate(
    const ParsedSource &source,
    const std::optional<SourceInput> &styleSheet,
    const QString &defaults,
    const std::shared_ptr<PackageResources> &package,
    const FragmentTransform &transform,
    const RenderProfile &profile,
    std::unique_ptr<RenderCandidate> &output,
    Diagnostic &error)
{
    HtmlComposer composer;
    MappedHtml html;
    if (!composer.render(
            source,
            styleSheet,
            defaults,
            html,
            error,
            package,
            transform,
            profile.paragraphClassifier))
        return false;
    auto candidate = std::make_unique<RenderCandidate>();
    candidate->html = std::move(html.text);
    candidate->mappings = std::move(html.mappings);
    candidate->resources = package;
    candidate->document = std::make_unique<CandidateDocument>();
    if (profile.defaultFont)
        candidate->document->setDefaultFont(*profile.defaultFont);
    candidate->document->setPackageResources(package);
    QUrl base("multidocument:/");
    base.setPath("/" + source.input.path);
    candidate->document->setBaseUrl(package ? package->url(source.input.path) : base);
    candidate->document->setDefaultStyleSheet(defaults);
    auto option = candidate->document->defaultTextOption();
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    candidate->document->setDefaultTextOption(option);
    candidate->document->setHtml(candidate->html);
    candidate->document->recordUnresolvedResources(composer.unresolvedResources());
    candidate->document->setTextWidth(640);
    candidate->document->documentLayout()->documentSize();
    if (package && !candidate->document->unresolvedResources().isEmpty()) {
        const auto &request = candidate->document->unresolvedResources().first();
        QVariant ignored;
        if (package->load(request.type, request.url, ignored, error))
            error
                = {{source.input.path},
                   "Unexpected unresolved Qt resource: " + request.url.toString()};
        return false;
    }
    candidate->packageValidated = bool(package);
    candidate->document->setModified(false);
    output = std::move(candidate);
    return true;
}

QString normalizedNewlines(QString text)
{
    text.replace("\r\n", "\n");
    text.replace('\r', '\n');
    return text;
}

} // namespace

bool HtmlComposer::append(MappedHtml &output, const QString &text, const SourceSpan &source)
{
    if (text.size() > DocumentLimits::maxObjectBytes - output.text.size()) {
        diagnostic = {source, "Generated HTML exceeds the composition limit."};
        return false;
    }
    if (!text.isEmpty()) {
        output.mappings.append({output.text.size(), text.size(), source});
        output.text += text;
    }
    return true;
}

bool HtmlComposer::append(MappedHtml &output, const MappedHtml &fragment)
{
    const int start = output.text.size();
    if (fragment.text.size() > DocumentLimits::maxObjectBytes - start) {
        diagnostic
            = {fragment.mappings.isEmpty() ? SourceSpan() : fragment.mappings.first().source,
               "Generated HTML exceeds the composition limit."};
        return false;
    }
    output.text += fragment.text;
    for (auto mapping : fragment.mappings) {
        mapping.htmlOffset += start;
        output.mappings.append(std::move(mapping));
    }
    return true;
}

QString HtmlComposer::escapedText(const QString &text)
{
    QString result;
    result.reserve(text.size());
    for (int i = 0; i < text.size(); ++i) {
        const auto ch = text[i];
        if (ch == '<')
            result += "&lt;";
        else if (ch == '>')
            result += "&gt;";
        else if (ch == '&') {
            // Preserve explicit entities; escape ordinary ampersands.
            int next = i + 1;
            if (next < text.size() && text[next] == '#')
                ++next;
            const int start = next;
            while (next < text.size() && next - start < 32 && text[next].isLetterOrNumber())
                ++next;
            result += next > start && next < text.size() && text[next] == ';' ? "&" : "&amp;";
        } else
            result += ch;
    }
    return result;
}

QString HtmlComposer::paragraphClasses(const QString &html) const
{
    if (!classifier)
        return {};
    // Extract visible text without allowing any resource loading in the probe.
    CandidateDocument probe;
    probe.setHtml(html);
    return classifier->classes(probe.toRawText()).join(' ');
}

bool HtmlComposer::blockTag(const QString &name)
{
    // A layout distinction, not a whitelist: all other HTML is passed through too.
    static const QStringList names
        = {"!declaration", "address", "article", "aside", "blockquote", "body",       "center",
           "dd",           "div",     "dl",      "dt",    "fieldset",   "figcaption", "figure",
           "footer",       "form",    "h1",      "h2",    "h3",         "h4",         "h5",
           "h6",           "head",    "header",  "hr",    "html",       "li",         "main",
           "nav",          "ol",      "p",       "pre",   "script",     "section",    "style",
           "table",        "tbody",   "td",      "tfoot", "th",         "thead",      "title",
           "tr",           "ul"};
    return names.contains(name);
}

QString HtmlComposer::attributes(const MarkupNode &node, const QString &defaultClass)
{
    auto attributes = node.attributes;
    attributes["class"] = defaultClass
                          + (attributes.value("class").isEmpty() ? QString()
                                                                 : " " + attributes.value("class"));
    QString html;
    for (auto it = attributes.constBegin(); it != attributes.constEnd(); ++it)
        html += " " + it.key() + "=\"" + it.value().toHtmlEscaped() + "\"";
    return html;
}

bool HtmlComposer::custom(const MarkupNode &node, MappedHtml &output)
{
    if (node.kind == MarkupNode::Kind::Extension) {
        QString html;
        Diagnostic error;
        if (!node.extension || !node.extension->render(html, error) || !error.message.isEmpty()) {
            diagnostic = error;
            if (diagnostic.source.path.isEmpty())
                diagnostic.source = node.source;
            if (diagnostic.message.isEmpty())
                diagnostic.message = "A source extension could not render its content.";
            return false;
        }
        if (transform && !transform(html, node.source, diagnostic))
            return false;
        return append(output, "\n\n" + html + "\n\n", node.source);
    }
    if (node.kind == MarkupNode::Kind::Included)
        return nodes(node.children, node.inputType == ObjectType::Text, false, output);
    if (node.kind == MarkupNode::Kind::Include) {
        diagnostic = {node.source, "Include resolution is not available in this composition stage."};
        return false;
    }
    if (node.kind == MarkupNode::Kind::Lines) {
        auto children = node.children;
        // Delimiter lines are not extra verse lines. Internal empty lines remain.
        if (!children.isEmpty() && children.first().kind == MarkupNode::Kind::Text) {
            auto &first = children.first().text;
            if (first.startsWith("\r\n"))
                first.remove(0, 2);
            else if (first.startsWith('\n') || first.startsWith('\r'))
                first.remove(0, 1);
        }
        if (!children.isEmpty() && children.last().kind == MarkupNode::Kind::Text) {
            auto &last = children.last().text;
            if (last.endsWith("\r\n"))
                last.chop(2);
            else if (last.endsWith('\n') || last.endsWith('\r'))
                last.chop(1);
        }
        return append(output, "<p" + attributes(node, "lines") + ">", node.source)
               && nodes(children, false, true, output) && append(output, "</p>", node.source);
    }
    MappedHtml markdown;
    for (const auto &child : node.children) {
        if (child.kind == MarkupNode::Kind::Text || child.kind == MarkupNode::Kind::Html) {
            auto text = child.text;
            static const QStringList voidTags
                = {"area",
                   "base",
                   "br",
                   "col",
                   "embed",
                   "hr",
                   "img",
                   "input",
                   "link",
                   "meta",
                   "param",
                   "source",
                   "track",
                   "wbr"};
            // Qt 5.15's Markdown importer counts HTML start/end tags, including
            // void elements. Balance them for that importer without changing
            // attributes or the stored source.
            if (child.kind == MarkupNode::Kind::Html && !child.closing && !child.selfClosing
                && voidTags.contains(child.tagName) && text.endsWith('>'))
                text.insert(text.size() - 1, '/');
            if (!append(markdown, text, child.source))
                return false;
        } else if (child.kind == MarkupNode::Kind::Literal) {
            if (!append(markdown, child.text.toHtmlEscaped(), child.source))
                return false;
        } else if (!custom(child, markdown))
            return false;
    }
    CandidateDocument document;
    document.setPackageResources(package);
    document.setBaseUrl(package ? package->url(node.source.path) : baseUrl);
    document.setDefaultStyleSheet(effectiveCss);
    document.setMarkdown(markdown.text, QTextDocument::MarkdownDialectGitHub);
    const auto html = document.toHtml();
    const int body = html.indexOf("<body");
    const int start = html.indexOf('>', body) + 1;
    const int end = html.lastIndexOf("</body>");
    if (body < 0 || start == 0 || end < start) {
        diagnostic = {node.source, "Qt could not create a Markdown HTML fragment."};
        return false;
    }
    auto fragment = html.mid(start, end - start);
    if (transform && !transform(fragment, node.source, diagnostic))
        return false;
    for (const auto &request : document.unresolvedResources()) {
        QVariant ignored;
        Diagnostic error;
        if (!package || !package->load(request.type, request.url, ignored, error))
            requests.append(request);
    }
    // The Qt-generated body attributes contain its temporary default font.
    // Keep the body contents so the final document's CSS can supply that font.
    return append(output, "<div" + attributes(node, "markdown") + ">", node.source)
           && append(output, fragment, node.source) && append(output, "</div>", node.source);
}

bool HtmlComposer::nodes(
    const QVector<MarkupNode> &input, bool paragraphs, bool lines, MappedHtml &output)
{
    MappedHtml paragraph;
    SourceSpan paragraphSource;
    QStringList blocks;
    bool hasContent = false;
    const auto flush = [&] {
        if (!hasContent) {
            paragraph = {};
            return true;
        }
        while (!paragraph.text.isEmpty() && paragraph.text.back().isSpace())
            paragraph.text.chop(1);
        while (!paragraph.mappings.isEmpty()) {
            auto &last = paragraph.mappings.last();
            if (last.htmlOffset < paragraph.text.size()) {
                last.htmlLength = paragraph.text.size() - last.htmlOffset;
                break;
            }
            paragraph.mappings.removeLast();
        }
        const auto classes = paragraphClasses(paragraph.text);
        const auto start = classes.isEmpty() ? QString("<p>")
                                             : "<p class=\"" + classes.toHtmlEscaped() + "\">";
        const bool ok = append(output, start, paragraphSource) && append(output, paragraph)
                        && append(output, "</p>", paragraphSource);
        paragraph = {};
        hasContent = false;
        return ok;
    };
    for (const auto &node : input) {
        if (node.kind == MarkupNode::Kind::Markdown || node.kind == MarkupNode::Kind::Lines
            || node.kind == MarkupNode::Kind::Include || node.kind == MarkupNode::Kind::Included
            || node.kind == MarkupNode::Kind::Extension) {
            if (!flush() || !custom(node, output))
                return false;
            continue;
        }
        const bool block = node.kind == MarkupNode::Kind::Html && blockTag(node.tagName);
        if (block) {
            if (!flush() || !append(output, node.text, node.source))
                return false;
            if (node.closing) {
                const int index = blocks.lastIndexOf(node.tagName);
                if (index >= 0)
                    blocks = blocks.mid(0, index);
            } else if (!node.selfClosing && node.tagName != "hr")
                blocks.append(node.tagName);
            continue;
        }
        auto &target = paragraphs && blocks.isEmpty() ? paragraph : output;
        if (node.kind != MarkupNode::Kind::Text) {
            if (&target == &paragraph && !hasContent && node.kind == MarkupNode::Kind::Html
                && node.tagName.isEmpty()) {
                if (!append(output, node.text, node.source))
                    return false;
                continue; // A standalone comment does not create an empty paragraph.
            }
            if (&target == &paragraph) {
                if (!hasContent)
                    paragraphSource = node.source;
                hasContent = true;
            }
            const auto text = node.kind == MarkupNode::Kind::Literal ? node.text.toHtmlEscaped()
                                                                     : node.text;
            if (!append(target, text, node.source))
                return false;
            continue;
        }
        if (!paragraphs || !blocks.isEmpty()) {
            const auto text = lines
                                  ? escapedText(normalizedNewlines(node.text)).replace("\n", "<br/>")
                                  : node.text;
            if (!append(target, text, node.source))
                return false;
            continue;
        }
        const auto text = normalizedNewlines(node.text);
        int begin = 0;
        while (begin < text.size()) {
            int next = text.indexOf('\n', begin);
            if (next < 0)
                next = text.size();
            const auto piece = text.mid(begin, next - begin);
            if (!hasContent && !piece.trimmed().isEmpty())
                paragraphSource = node.source;
            hasContent |= !piece.trimmed().isEmpty();
            if (!append(paragraph, escapedText(piece), node.source))
                return false;
            if (next == text.size())
                break;
            int after = next + 1;
            while (after < text.size() && (text[after] == ' ' || text[after] == '\t'))
                ++after;
            if (after < text.size() && text[after] == '\n') {
                if (!flush())
                    return false;
                begin = after + 1;
            } else {
                if (!append(paragraph, " ", node.source))
                    return false;
                begin = next + 1;
            }
        }
    }
    return flush();
}

bool HtmlComposer::collectStyles(QVector<MarkupNode> &input)
{
    QVector<MarkupNode> kept;
    bool inStyle = false;
    for (auto &node : input) {
        if (node.kind == MarkupNode::Kind::Html && node.tagName == "style" && !node.closing)
            inStyle = true;
        if (inStyle) {
            if (node.kind == MarkupNode::Kind::Text) {
                effectiveCss += node.text + "\n";
                if (!append(styles, node.text + "\n", node.source))
                    return false;
            }
            if (node.kind == MarkupNode::Kind::Html && node.tagName == "style" && node.closing)
                inStyle = false;
        } else {
            if (!collectStyles(node.children))
                return false;
            kept.append(std::move(node));
        }
    }
    input = std::move(kept);
    return true;
}

bool HtmlComposer::render(
    const ParsedSource &source,
    const std::optional<SourceInput> &styleSheet,
    const QString &baseStyleSheet,
    MappedHtml &output,
    Diagnostic &error,
    const std::shared_ptr<PackageResources> &package,
    const FragmentTransform &transform,
    const std::shared_ptr<const ParagraphClassifier> &classifier)
{
    this->classifier = classifier;
    this->package = package;
    this->transform = transform;
    auto parsed = source;
    baseUrl = QUrl("multidocument:/");
    baseUrl.setPath("/" + source.input.path);
    effectiveCss = baseStyleSheet + "\n";
    if (!collectStyles(parsed.nodes)) {
        error = diagnostic;
        return false;
    }
    if (styleSheet) {
        const SourceSpan span{styleSheet->path, 0, styleSheet->text.size()};
        if (!append(styles, styleSheet->text + "\n", span)) {
            error = diagnostic;
            return false;
        }
        effectiveCss += styleSheet->text;
    }
    MappedHtml candidate;
    if (!styles.text.isEmpty()) {
        const auto origin = styles.mappings.first().source;
        if (!append(candidate, "<style type=\"text/css\">\n", origin) || !append(candidate, styles)
            || !append(candidate, "</style>\n", origin)) {
            error = diagnostic;
            return false;
        }
    }
    if (!nodes(parsed.nodes, source.input.type == ObjectType::Text, false, candidate)) {
        error = diagnostic;
        return false;
    }
    output = std::move(candidate);
    return true;
}

const QVector<ResourceRequest> &HtmlComposer::unresolvedResources() const
{
    return requests;
}

bool Composer::compose(
    const SourceInput &source,
    const std::optional<SourceInput> &styleSheet,
    std::unique_ptr<RenderCandidate> &output,
    Diagnostic &error,
    const RenderProfile &profile)
{
    ParsedSource parsed;
    if (!SourceParser::parse(source, parsed, error, profile.sourceExtensions))
        return false;
    if (styleSheet && styleSheet->type != ObjectType::Css) {
        error = {{styleSheet->path}, "The selected stylesheet is not a CSS object."};
        return false;
    }
    // Qt applies styles as it encounters content, and separate style elements
    // do not reliably give later equal selectors priority. Use one ordered sheet
    // before the body, ending with selected CSS. Specificity remains Qt's.
    return buildCandidate(
        parsed,
        styleSheet,
        extensionStyles(profile.sourceExtensions) + profile.baseStyleSheet,
        {},
        {},
        profile,
        output,
        error);
}

bool Composer::compose(
    const MultiDocument &snapshot,
    std::unique_ptr<RenderCandidate> &output,
    Diagnostic &error,
    const QString &objectId,
    const RenderProfile &profile)
{
    error = {};
    PackageResolver resolver(snapshot, profile.sourceExtensions);
    ParsedSource source;
    std::optional<SourceInput> style;
    if (!resolver.prepare(objectId, source, style, error))
        return false;
    auto defaults = extensionStyles(profile.sourceExtensions) + profile.baseStyleSheet;
    if (!resolver.rewriteStyleDefaults(defaults, {source.input.path}, error))
        return false;
    if (!buildCandidate(
            source,
            style,
            defaults,
            resolver.resources(),
            [&resolver](QString &html, const SourceSpan &source, Diagnostic &error) {
                return resolver.rewriteFragment(html, source, error);
            },
            profile,
            output,
            error))
        return false;
    output->references = resolver.references();
    return true;
}

} // namespace multidocument::render
