#include "multidocument/imagedecoder.h"

#include "references_p.h"
#include <QBuffer>
#include <QImageReader>
#include <QXmlStreamReader>

namespace multidocument::render {

bool ImageDecoder::decode(
    const QByteArray &data,
    const SourceSpan &source,
    DecodedImage &output,
    Diagnostic &error,
    qint64 pixelBudget)
{
    error = {};
    pixelBudget = qBound(qint64(0), pixelBudget, maxTotalPixels);
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    const auto format = reader.format();
    if (format.isEmpty()) {
        error = {source, "Cannot decode image: unsupported or invalid image data."};
        return false;
    }
    if (format == "svgz") {
        error = {source, "Compressed SVG is not supported by the image decoder."};
        return false;
    }
    qint64 embeddedPixels = 0;
    if (format == "svg" && !svg(data, source, embeddedPixels, pixelBudget, error))
        return false;
    const auto size = reader.size();
    const auto pixels = qint64(size.width()) * size.height();
    if (size.isEmpty() || pixels > maxImagePixels || pixels > pixelBudget - embeddedPixels) {
        error = {source, "Invalid image dimensions or decoded-image budget exceeded."};
        return false;
    }
    const auto image = reader.read();
    if (image.isNull()) {
        error = {source, "Cannot decode image: " + reader.errorString()};
        return false;
    }
    const auto decodedPixels = qMax(pixels, qint64(image.width()) * image.height());
    if (decodedPixels > maxImagePixels || decodedPixels > pixelBudget - embeddedPixels) {
        error = {source, "Decoded-image budget exceeded."};
        return false;
    }
    output = {image, format, decodedPixels + embeddedPixels};
    return true;
}

bool ImageDecoder::svg(
    const QByteArray &data,
    const SourceSpan &source,
    qint64 &imagePixels,
    qint64 pixelBudget,
    Diagnostic &error)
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
                if (size.isEmpty() || pixels > maxImagePixels
                    || pixels > pixelBudget - imagePixels) {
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

} // namespace multidocument::render
