#pragma once

#include "multidocument/render_export.h"

#include <memory>
#include <QSet>
#include <QTextDocument>
#include <QUrl>
#include <QVector>

namespace multidocument::render {

class PackageResources;

struct ResourceRequest
{
    int type = QTextDocument::UnknownResource;
    QUrl url;
};

// A detached candidate, never a browser/file loader. M08 supplies archive resources.
class CandidateDocument : public QTextDocument
{
public:
    CandidateDocument();

    const QVector<ResourceRequest> &unresolvedResources() const;

    void recordUnresolvedResources(const QVector<ResourceRequest> &resources);

    void setPackageResources(const std::shared_ptr<const PackageResources> &resources);

protected:
    QVariant loadResource(int type, const QUrl &name) override;

private:
    QVector<ResourceRequest> requests;
    QSet<QPair<int, QUrl>> requested;
    std::shared_ptr<const PackageResources> package;
};

} // namespace multidocument::render
