#include "packageresolver_p.h"

#include "multidocument/documentlimits.h"
#include "multidocument/internalpath.h"
#include <QBuffer>
#include <QImageReader>
#include <QScopedValueRollback>
#include <QTextCodec>
#include <QTextDocument>
#include <QXmlStreamReader>

namespace multidocument::render {

PackageResolver::PackageResolver(const MultiDocument &snapshot)
    : snapshot(snapshot)
    , catalog(std::make_shared<PackageResources>(snapshot.id()))
{}

std::shared_ptr<PackageResources> PackageResolver::resources() const
{
    return catalog;
}

const QVector<PackageReference> &PackageResolver::references() const
{
    return recorded;
}

bool PackageResolver::read(const DocumentObject &object, SourceInput &input, Diagnostic &error)
{
    const auto existing = inputs.constFind(object.metadata.path);
    if (existing != inputs.constEnd()) {
        input = *existing;
        return true;
    }
    QTextCodec::ConverterState state;
    input
        = {object.metadata.path,
           object.metadata.type,
           QTextCodec::codecForName("UTF-8")
               ->toUnicode(object.data.constData(), object.data.size(), &state)};
    if (state.invalidChars || state.remainingChars) {
        error = {{input.path}, "The source is not valid UTF-8."};
        return false;
    }
    inputs.insert(input.path, input);
    return true;
}

bool PackageResolver::resolve(
    ReferenceKind kind,
    const QString &value,
    const SourceSpan &source,
    const DocumentObject *&object,
    QUrl &url,
    Diagnostic &error)
{
    object = nullptr;
    url = QUrl(value.trimmed(), QUrl::TolerantMode);
    const auto fail = [&](const QString &message) {
        error = {source, message};
        return false;
    };
    if (!url.isValid())
        return fail("Invalid reference URL: " + value);
    const auto scheme = url.scheme().toLower();
    if (kind == ReferenceKind::Link && (scheme == "http" || scheme == "https" || scheme == "mailto"))
        return true;
    const bool absolute = scheme == "multidocument";
    if (absolute) {
        if (url.host() != snapshot.id() || !url.userInfo().isEmpty() || url.port() != -1)
            return fail("The reference belongs to a different MultiDocument.");
    } else if (!scheme.isEmpty() || !url.authority().isEmpty())
        return fail("Only package resources can be loaded: " + value);
    if (url.hasQuery())
        return fail("Package references cannot contain a query; encode '?' in file names as %3F.");
    if (kind == ReferenceKind::Include && url.hasFragment())
        return fail("Include references cannot select a fragment.");

    // Decode once, before path normalization. QUrl::resolved() would conceal
    // attempts to traverse above the package root.
    const auto bytes = QByteArray::fromPercentEncoding(url.path(QUrl::FullyEncoded).toUtf8());
    QTextCodec::ConverterState state;
    const auto path
        = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    if (state.invalidChars || state.remainingChars)
        return fail("The reference path is not valid UTF-8.");
    QString resolved;
    QString pathError;
    if (absolute) {
        if (!path.startsWith('/') || !InternalPath::validate(path.mid(1), pathError))
            return fail("Invalid package URL path: " + pathError);
        resolved = path.mid(1);
    } else if (!InternalPath::resolve(source.path, path, resolved, pathError))
        return fail(pathError);
    object = snapshot.objectAtPath(resolved);
    if (!object)
        return fail("Referenced file \"" + resolved + "\" is missing.");
    url = catalog->url(resolved, url.fragment(QUrl::FullyDecoded));
    return true;
}

bool PackageResolver::image(const DocumentObject &object, const SourceSpan &source, Diagnostic &error)
{
    if (images.contains(object.metadata.path))
        return true;
    if (object.metadata.type != ObjectType::Image) {
        error = {source, "The referenced object is not an image: " + object.metadata.path};
        return false;
    }
    QBuffer buffer;
    buffer.setData(object.data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    const auto format = reader.format();
    if (format == "svgz") {
        error = {source, "Compressed SVG is not supported by the package resource adapter."};
        return false;
    }
    if (format == "svg" && !svg(object.data, source, error))
        return false;
    const auto size = reader.size();
    const auto pixels = qint64(size.width()) * size.height();
    if (!size.isValid() || pixels > 32 * 1024 * 1024 || pixels > 64 * 1024 * 1024 - imagePixels) {
        error
            = {source,
               "Invalid image dimensions or decoded-image budget exceeded: " + object.metadata.path};
        return false;
    }
    const auto image = reader.read();
    if (image.isNull()) {
        error
            = {source,
               "Cannot decode image \"" + object.metadata.path + "\": " + reader.errorString()};
        return false;
    }
    imagePixels += pixels;
    images.insert(object.metadata.path);
    catalog->insert(object.metadata.path, QTextDocument::ImageResource, image, source);
    return true;
}

bool PackageResolver::svg(const QByteArray &data, const SourceSpan &source, Diagnostic &error)
{
    // QtSvg performs its own file reads for linked images and xml-stylesheet.
    // Validate before even asking QImageReader for SVG dimensions.
    QXmlStreamReader xml(data);
    bool inStyle = false;
    const auto localCss = [&](const QString &css) {
        QString ignored;
        return ReferenceText::rewriteCss(
            css,
            source,
            [](ReferenceKind,
               const QString &value,
               const SourceSpan &source,
               QString &rewritten,
               Diagnostic &error) {
                if (!value.startsWith('#')) {
                    error = {source, "SVG resource URLs must be local fragment references."};
                    return false;
                }
                rewritten = value;
                return true;
            },
            ignored,
            error);
    };
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isDTD()
            || (xml.isProcessingInstruction()
                && xml.processingInstructionTarget() == "xml-stylesheet")) {
            error
                = {source,
                   "SVG DTDs and linked stylesheets are not supported by the package adapter."};
            return false;
        }
        if (xml.isStartElement()) {
            inStyle = xml.name() == "style";
            for (const auto &attribute : xml.attributes()) {
                if (attribute.name() == "style" && !localCss(attribute.value().toString()))
                    return false;
                if (attribute.name() != "href")
                    continue;
                const auto value = attribute.value().toString().trimmed();
                if (xml.name() != "image" && value.startsWith('#'))
                    continue;
                if (xml.name() != "image" || !value.startsWith("data:")
                    || !value.contains("base64,")) {
                    error = {
                        source,
                        "SVG images must be self-contained; linked SVG assets are not supported."};
                    return false;
                }
                QByteArray embedded = QByteArray::fromBase64(
                    value.mid(value.lastIndexOf("base64,") + 7).toLatin1());
                QBuffer buffer(&embedded);
                buffer.open(QIODevice::ReadOnly);
                QImageReader reader(&buffer);
                const auto format = reader.format();
                if (format.isEmpty() || format == "svg" || format == "svgz") {
                    error = {source, "SVG data images must contain a supported raster format."};
                    return false;
                }
                const auto size = reader.size();
                const auto pixels = qint64(size.width()) * size.height();
                if (!size.isValid() || pixels > 32 * 1024 * 1024
                    || pixels > 64 * 1024 * 1024 - imagePixels) {
                    error = {source, "SVG embedded-image budget exceeded."};
                    return false;
                }
                imagePixels += pixels;
            }
        } else if (xml.isEndElement() && xml.name() == "style")
            inStyle = false;
        else if (xml.isCharacters() && inStyle && !localCss(xml.text().toString()))
            return false;
    }
    if (xml.hasError()) {
        error = {source, "Invalid SVG XML: " + xml.errorString()};
        return false;
    }
    return true;
}

bool PackageResolver::style(const DocumentObject &object, const SourceSpan &source, Diagnostic &error)
{
    if (styles.contains(object.metadata.path) || activeStyles.contains(object.metadata.path))
        return true;
    if (object.metadata.type != ObjectType::Css) {
        error = {source, "The referenced object is not a stylesheet: " + object.metadata.path};
        return false;
    }
    if (activeStyles.size() >= 64) {
        error = {source, "Stylesheet import depth exceeds 64 levels."};
        return false;
    }
    SourceInput input;
    if (!read(object, input, error))
        return false;
    activeStyles.insert(input.path);
    // Cyclic CSS imports are left to Qt's existing once-per-URL handling.
    catalog->insert(input.path, QTextDocument::StyleSheetResource, input.text, source);
    if (!rewriteCss(input.text, {input.path, 0, input.text.size()}, error))
        return false;
    activeStyles.remove(input.path);
    styles.insert(input.path, input);
    catalog->insert(input.path, QTextDocument::StyleSheetResource, input.text, source);
    return true;
}

bool PackageResolver::reference(
    ReferenceKind kind,
    const QString &value,
    const SourceSpan &source,
    QString &rewritten,
    Diagnostic &error)
{
    const DocumentObject *object;
    QUrl url;
    if (!resolve(kind, value, source, object, url, error))
        return false;
    if (object) {
        if (kind == ReferenceKind::Image && !image(*object, source, error))
            return false;
        if (kind == ReferenceKind::StyleSheet && !style(*object, source, error))
            return false;
        if (kind == ReferenceKind::CssAsset) {
            if (object->metadata.type == ObjectType::Image) {
                if (!image(*object, source, error))
                    return false;
            } else if (object->metadata.type == ObjectType::Css) {
                if (!style(*object, source, error))
                    return false;
            } else
                catalog->insert(
                    object->metadata.path, QTextDocument::UserResource, object->data, source);
        }
    }
    recorded.append(
        {kind,
         source,
         object ? object->metadata.id : QString(),
         object ? object->metadata.path : QString(),
         url});
    rewritten = url.toString(QUrl::FullyEncoded);
    return true;
}

SourceSpan PackageResolver::origin(const SourceSpan &source, const QString &value) const
{
    if (!fragmentOrigin || source.path != fragmentOrigin->path)
        return source;
    const auto input = inputs.constFind(fragmentOrigin->path);
    if (input != inputs.constEnd()) {
        const int position = input->text.indexOf(value, fragmentOrigin->offset);
        if (position >= 0 && position < fragmentOrigin->offset + fragmentOrigin->length)
            return SourceLocations(input->text, {input->path}).at(position, value.size());
    }
    return *fragmentOrigin;
}

bool PackageResolver::rewriteCss(QString &css, const SourceSpan &source, Diagnostic &error)
{
    QString output;
    if (!ReferenceText::rewriteCss(
            css,
            source,
            [this](
                ReferenceKind kind,
                const QString &value,
                const SourceSpan &source,
                QString &url,
                Diagnostic &error) {
                return reference(kind, value, origin(source, value), url, error);
            },
            output,
            error))
        return false;
    css = std::move(output);
    return true;
}

bool PackageResolver::rewriteTag(MarkupNode &node, Diagnostic &error)
{
    if (node.closing || node.tagName.isEmpty() || node.tagName == "!declaration")
        return true;
    const auto attributes = ReferenceText::htmlAttributes(node.text);
    QMap<QString, QString> values;
    for (const auto &attribute : attributes)
        values[attribute.name] = attribute.value;
    const SourceLocations locations(node.text, node.source);
    const bool linkedStyle = node.tagName == "link"
                             && values.value("rel").toLower().simplified().split(' ').contains(
                                 "stylesheet");
    if (linkedStyle && values.contains("href")) {
        QString url;
        SourceSpan source = node.source;
        for (const auto &attribute : attributes) {
            if (attribute.name == "href")
                source = origin(locations.at(attribute.valueStart), attribute.value);
        }
        if (!reference(ReferenceKind::StyleSheet, values.value("href"), source, url, error))
            return false;
        const auto path = QUrl(url).path(QUrl::FullyDecoded).mid(1);
        const auto css = styles.value(path);
        MarkupNode open;
        open.kind = MarkupNode::Kind::Html;
        open.tagName = "style";
        open.text = "<style>";
        open.source = {css.path};
        MarkupNode text;
        text.text = css.text;
        text.source = {css.path, 0, css.text.size()};
        auto close = open;
        close.text = "</style>";
        close.closing = true;
        node.kind = MarkupNode::Kind::Included;
        node.inputType = ObjectType::Html;
        node.children = {open, text, close};
        return true;
    }
    QString tag = node.text;
    for (auto it = attributes.crbegin(); it != attributes.crend(); ++it) {
        std::optional<ReferenceKind> kind;
        if (node.tagName == "img" && (it->name == "src" || it->name == "source"))
            kind = ReferenceKind::Image;
        else if (node.tagName == "a" && it->name == "href")
            kind = ReferenceKind::Link;
        else if (it->name == "background")
            kind = ReferenceKind::Image;
        QString value = it->value;
        const auto source = origin(locations.at(it->valueStart), value);
        if (kind) {
            if (!reference(*kind, value, source, value, error))
                return false;
        } else if (it->name == "style") {
            if (!rewriteCss(value, source, error))
                return false;
        } else
            continue;
        tag.replace(it->start, it->end - it->start, '"' + value.toHtmlEscaped() + '"');
    }
    node.text = std::move(tag);
    return true;
}

bool PackageResolver::include(MarkupNode &node, int depth, Diagnostic &error)
{
    QString url;
    if (!reference(ReferenceKind::Include, node.attributes.value("href"), node.source, url, error))
        return false;
    const auto *object = snapshot.objectAtPath(QUrl(url).path(QUrl::FullyDecoded).mid(1));
    if (object->metadata.type != ObjectType::Text && object->metadata.type != ObjectType::Html) {
        error = {node.source, "Only text and HTML objects can be included."};
        return false;
    }
    if (activeIncludes.contains(object->metadata.id)) {
        QStringList chain;
        for (const auto &id : activeIncludes)
            chain.append(snapshot.object(id)->metadata.path);
        chain.append(object->metadata.path);
        error = {node.source, "Cyclic include: " + chain.join(" -> ")};
        return false;
    }
    if (activeIncludes.size() >= 64) {
        error = {node.source, "Include depth exceeds 64 levels."};
        return false;
    }
    auto cached = parsed.constFind(object->metadata.id);
    ParsedSource input;
    if (cached == parsed.constEnd()) {
        SourceInput source;
        if (!read(*object, source, error) || !SourceParser::parse(source, input, error))
            return false;
        parsed.insert(object->metadata.id, input);
    } else
        input = *cached;
    expandedCharacters += input.input.text.size();
    if (expandedCharacters > DocumentLimits::maxObjectBytes) {
        error = {node.source, "Expanded includes exceed the source-character budget."};
        return false;
    }
    activeIncludes.append(object->metadata.id);
    node.kind = MarkupNode::Kind::Included;
    node.inputType = input.input.type;
    node.children = input.nodes;
    if (!expand(node.children, depth + 1, error))
        return false;
    activeIncludes.removeLast();
    return true;
}

bool PackageResolver::expand(QVector<MarkupNode> &nodes, int depth, Diagnostic &error)
{
    if (depth > 128 || expandedNodes + nodes.size() > 250000) {
        error
            = {nodes.isEmpty() ? SourceSpan() : nodes.first().source,
               "Expanded markup exceeds the nesting or node budget."};
        return false;
    }
    expandedNodes += nodes.size();
    bool inStyle = false;
    for (auto &node : nodes) {
        if (node.kind == MarkupNode::Kind::Include) {
            if (!include(node, depth, error))
                return false;
        } else if (node.kind == MarkupNode::Kind::Html) {
            if (node.tagName == "style")
                inStyle = !node.closing;
            if (!rewriteTag(node, error))
                return false;
        } else if (node.kind == MarkupNode::Kind::Text && inStyle) {
            if (!rewriteCss(node.text, node.source, error))
                return false;
        } else {
            if (node.attributes.contains("style")) {
                QScopedValueRollback<std::optional<SourceSpan>>
                    guard(fragmentOrigin, fragmentOrigin.value_or(node.source));
                if (!rewriteCss(node.attributes["style"], node.source, error))
                    return false;
            }
            if (!expand(node.children, depth + 1, error))
                return false;
        }
    }
    return true;
}

bool PackageResolver::flatten(const QVector<MarkupNode> &nodes, QString &html)
{
    for (const auto &node : nodes) {
        if (node.kind == MarkupNode::Kind::Included) {
            if (!flatten(node.children, html))
                return false;
        } else if (node.kind == MarkupNode::Kind::Html || node.kind == MarkupNode::Kind::Text)
            html += node.text;
        else if (node.kind == MarkupNode::Kind::Literal)
            html += node.text.toHtmlEscaped();
        else
            return false;
    }
    return true;
}

bool PackageResolver::rewriteFragment(QString &html, const SourceSpan &source, Diagnostic &error)
{
    QScopedValueRollback<std::optional<SourceSpan>> guard(fragmentOrigin, source);
    ParsedSource parsed;
    if (!SourceParser::parse({source.path, ObjectType::Html, html}, parsed, error))
        return false;
    for (auto &node : parsed.nodes)
        node.source = source;
    if (!expand(parsed.nodes, 0, error))
        return false;
    QString output;
    if (!flatten(parsed.nodes, output)) {
        error = {source, "Qt returned an unexpected own element in a Markdown fragment."};
        return false;
    }
    html = std::move(output);
    return true;
}

bool PackageResolver::prepare(
    const QString &objectId,
    ParsedSource &source,
    std::optional<SourceInput> &styleSheet,
    Diagnostic &error)
{
    const auto *object = snapshot.object(objectId.isEmpty() ? snapshot.mainObjectId() : objectId);
    if (!object) {
        error = {{}, "No main document or requested object is available."};
        return false;
    }
    SourceInput input;
    if (!read(*object, input, error) || !SourceParser::parse(input, source, error))
        return false;
    parsed.insert(object->metadata.id, source);
    expandedCharacters = input.text.size();
    activeIncludes.append(object->metadata.id);
    if (!expand(source.nodes, 0, error))
        return false;
    activeIncludes.removeLast();
    if (!snapshot.styleSheetObjectId().isEmpty()) {
        const auto *object = snapshot.object(snapshot.styleSheetObjectId());
        if (!object) {
            error = {{}, "The selected stylesheet is missing."};
            return false;
        }
        if (!style(*object, {object->metadata.path}, error))
            return false;
        styleSheet = styles.value(object->metadata.path);
        recorded.append(
            {ReferenceKind::StyleSheet,
             {object->metadata.path},
             object->metadata.id,
             object->metadata.path,
             catalog->url(object->metadata.path)});
    }
    return true;
}

} // namespace multidocument::render
