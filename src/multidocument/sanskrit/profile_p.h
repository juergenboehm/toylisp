#pragma once

#include "profile.h"

namespace toylisp {

class SanskritParagraphClassifier final : public multidocument::render::ParagraphClassifier
{
public:
    QStringList classes(const QString &visibleText) const override;
};

} // namespace toylisp
