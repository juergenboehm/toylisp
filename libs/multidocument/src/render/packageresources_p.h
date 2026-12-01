#pragma once

#include "multidocument/source.h"
#include <QHash>
#include <QUrl>
#include <QVariant>

namespace multidocument::render {

class PackageResolver;

// Owns the prepared values, independently of sessions, ZIP devices or the builder.
class MULTIDOCUMENT_RENDER_EXPORT PackageResources
{
public:
    explicit PackageResources(const QString &documentId);

    QUrl url(const QString &path, const QString &fragment = {}) const;

    bool load(int type, const QUrl &url, QVariant &value, Diagnostic &error) const;

private:
    friend class PackageResolver;

    struct Entry
    {
        int type;
        QVariant value;
        SourceSpan origin;
    };

    void insert(const QString &path, int type, const QVariant &value, const SourceSpan &origin);

    QString documentId;
    QHash<QUrl, Entry> values;
};

} // namespace multidocument::render
