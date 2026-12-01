#pragma once

#include "sourceextension.h"
#include <optional>
#include <QFont>
#include <QStringList>

namespace multidocument::render {

// Called only for automatically composed paragraphs, with decoded visible text.
class MULTIDOCUMENT_RENDER_EXPORT ParagraphClassifier
{
public:
    virtual ~ParagraphClassifier();

    virtual QStringList classes(const QString &visibleText) const = 0;
};

// Explicit application policy. The default has no syntax or script-specific rules.
struct MULTIDOCUMENT_RENDER_EXPORT RenderProfile
{
    SourceExtensions sourceExtensions;
    std::shared_ptr<const ParagraphClassifier> paragraphClassifier;
    QString baseStyleSheet;
    std::optional<QFont> defaultFont;
};

} // namespace multidocument::render
