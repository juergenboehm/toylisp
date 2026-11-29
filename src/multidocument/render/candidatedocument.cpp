#include "candidatedocument.h"

#include <QImage>
#include <QVariant>

namespace multidocument::render {

CandidateDocument::CandidateDocument()
{
    setUndoRedoEnabled(false);
    setDefaultFont(QFont("DejaVu Sans", 12));
    setBaseUrl(QUrl("multidocument:/"));
}

const QVector<ResourceRequest> &CandidateDocument::unresolvedResources() const
{
    return requests;
}

void CandidateDocument::recordUnresolvedResources(const QVector<ResourceRequest> &resources)
{
    for (const auto &resource : resources) {
        const auto key = qMakePair(resource.type, resource.url);
        if (!requested.contains(key)) {
            requested.insert(key);
            requests.append(resource);
        }
    }
}

QVariant CandidateDocument::loadResource(int type, const QUrl &name)
{
    recordUnresolvedResources({{type, name}});

    if (type == ImageResource) {
        // Qt's image handler tries direct file loading after an invalid/null
        // resource. A non-null image prevents that fallback, even during layout.
        QImage placeholder(1, 1, QImage::Format_ARGB32_Premultiplied);
        placeholder.fill(Qt::transparent);
        addResource(type, name, placeholder);
        return placeholder;
    }
    return {};
}

} // namespace multidocument::render
