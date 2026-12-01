#pragma once

#include "multidocument/source.h"
#include "sourceextension.h"
#include <QHash>

namespace toylisp {

class SanskritReportReader final : public multidocument::render::SourceExtensionReader
{
public:
    explicit SanskritReportReader(const multidocument::render::SourceInput &source);

    multidocument::render::SourceMatchStatus match(
        const multidocument::render::SourceExtensionContext &context,
        multidocument::render::SourceExtensionMatch &output,
        multidocument::render::Diagnostic &error) const override;

private:
    multidocument::render::SourceInput source;
    QHash<int, int> reportEnds;
};

class SanskritReportContent final : public multidocument::render::SourceExtensionContent
{
public:
    explicit SanskritReportContent(QString text);

    bool render(QString &html, multidocument::render::Diagnostic &error) const override;

private:
    QString text;
};

} // namespace toylisp
