#pragma once

#include <QSet>
#include <QTextDocument>
#include <QUrl>
#include <QVector>

namespace multidocument::render {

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

protected:
    QVariant loadResource(int type, const QUrl &name) override;

private:
    QVector<ResourceRequest> requests;
    QSet<QPair<int, QUrl>> requested;
};

} // namespace multidocument::render
