#pragma once

#include "source.h"
#include <QImage>

namespace multidocument::render {

struct DecodedImage
{
    QImage image;
    QByteArray format;
    qint64 decodedPixels = 0;
};

// Shared in-memory decoder for embedded resources and standalone image views.
class ImageDecoder
{
public:
    static constexpr qint64 maxImagePixels = 32 * 1024 * 1024;
    static constexpr qint64 maxTotalPixels = 64 * 1024 * 1024;

    // Failure preserves output. The budget includes embedded SVG raster images.
    static bool decode(
        const QByteArray &data,
        const SourceSpan &source,
        DecodedImage &output,
        Diagnostic &error,
        qint64 pixelBudget = maxTotalPixels);

private:
    static bool svg(
        const QByteArray &data,
        const SourceSpan &source,
        qint64 &imagePixels,
        qint64 pixelBudget,
        Diagnostic &error);
};

} // namespace multidocument::render
