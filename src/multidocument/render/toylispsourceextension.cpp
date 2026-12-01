#include "toylispsourceextension_p.h"

#include "evaluationrenderer.h"

namespace multidocument::render {

StoredEvaluationContent::StoredEvaluationContent(
    std::shared_ptr<const StoredEvaluation> value, bool standalone)
    : stored(std::move(value))
    , standalone(standalone)
{}

bool StoredEvaluationContent::render(QString &html, Diagnostic &) const
{
    html = standalone ? StoredEvaluationRenderer::renderVerse(stored->output)
                      : StoredEvaluationRenderer::render(*stored);
    return true;
}

const StoredEvaluation &StoredEvaluationContent::value() const
{
    return *stored;
}

bool StoredEvaluationContent::isStandalone() const
{
    return standalone;
}

ToyLispSourceReader::ToyLispSourceReader(const SourceInput &source)
    : source(source)
    , index(this->source)
{}

SourceMatchStatus ToyLispSourceReader::match(
    const SourceExtensionContext &context, SourceExtensionMatch &output, Diagnostic &) const
{
    const int position = context.offset;
    if (position < 0 || position >= source.text.size()
        || (source.text[position] != '>' && source.text[position] != 'P'))
        return SourceMatchStatus::NoMatch;
    const auto *stored = index.at(position);
    if (!stored)
        return SourceMatchStatus::NoMatch;
    int end = stored->end;
    if (stored->standaloneVerse && !context.enclosingTag.isEmpty()) {
        const auto closer = "</" + context.enclosingTag;
        int at = source.text.indexOf(closer, position, Qt::CaseInsensitive);
        while (at >= 0 && at < end) {
            const int after = at + closer.size();
            if (after == source.text.size() || source.text[after].isSpace()
                || source.text[after] == '>' || source.text[after] == '/') {
                end = at;
                break;
            }
            at = source.text.indexOf(closer, after, Qt::CaseInsensitive);
        }
    }
    auto value = stored->evaluation;
    if (end < stored->end) {
        auto clipped = std::make_shared<StoredEvaluation>(*value);
        clipped->output = source.text.mid(position, end - position);
        clipped->outputSource.length = end - position;
        value = std::move(clipped);
    }
    output
        = {end,
           std::make_shared<StoredEvaluationContent>(std::move(value), stored->standaloneVerse)};
    return SourceMatchStatus::Matched;
}

std::unique_ptr<SourceExtensionReader> ToyLispSourceExtension::prepare(
    const SourceInput &source, Diagnostic &) const
{
    return std::make_unique<ToyLispSourceReader>(source);
}

QString ToyLispSourceExtension::styleSheet() const
{
    return StoredEvaluationRenderer::styleSheet();
}

SourceExtensions toyLispSourceExtensions()
{
    return {std::make_shared<ToyLispSourceExtension>()};
}

} // namespace multidocument::render
