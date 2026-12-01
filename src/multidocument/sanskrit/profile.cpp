#include "profile_p.h"

#include "multidocument/render/toylispsourceextension.h"
#include "reportrenderer.h"
#include "sourceextension.h"

using namespace multidocument;
using namespace multidocument::render;

namespace toylisp {

QStringList SanskritParagraphClassifier::classes(const QString &visibleText) const
{
    bool found = false;
    for (const auto code : visibleText.toUcs4()) {
        if (!QChar::isLetter(code))
            continue;
        if (QChar::script(code) != QChar::Script_Devanagari)
            return {};
        found = true;
    }
    return found ? QStringList{"devanagari"} : QStringList{};
}

DocumentTemplate SanskritProfile::documentTemplate()
{
    auto initial = MultiDocument::plainTextTemplate();
    for (auto &object : initial.objects) {
        if (object.path == initial.styleSheetPath)
            object.data += ".devanagari { font-size: 18pt; }\n";
    }
    return initial;
}

MultiDocument SanskritProfile::newDocument()
{
    MultiDocument document;
    QString error;
    if (!MultiDocument::create(documentTemplate(), document, error))
        qFatal("Invalid built-in Sanskrit document template: %s", qPrintable(error));
    return document;
}

RenderProfile SanskritProfile::rendering()
{
    RenderProfile profile;
    profile.sourceExtensions
        = {std::make_shared<ToyLispSourceExtension>(std::make_shared<SanskritReportRenderer>()),
           std::make_shared<SanskritSourceExtension>()};
    profile.paragraphClassifier = std::make_shared<SanskritParagraphClassifier>();
    profile.baseStyleSheet = SanskritReportRenderer::styleSheet();
    profile.defaultFont = QFont("DejaVu Sans", 12);
    return profile;
}

} // namespace toylisp
