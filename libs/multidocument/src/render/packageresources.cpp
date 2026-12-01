#include "packageresources_p.h"

#include <QTextDocument>

namespace multidocument::render {

PackageResources::PackageResources(const QString &documentId)
    : documentId(documentId)
{}

QUrl PackageResources::url(const QString &path, const QString &fragment) const
{
    QUrl value;
    value.setScheme("multidocument");
    value.setHost(documentId);
    value.setPath("/" + path);
    if (!fragment.isEmpty())
        value.setFragment(fragment, QUrl::DecodedMode);
    return value;
}

void PackageResources::insert(
    const QString &path, int type, const QVariant &value, const SourceSpan &origin)
{
    values.insert(url(path), {type, value, origin});
}

bool PackageResources::load(int type, const QUrl &name, QVariant &value, Diagnostic &error) const
{
    const auto key = name.adjusted(QUrl::RemoveFragment);
    const auto entry = values.constFind(key);
    if (entry == values.constEnd()) {
        error = {{name.path().mid(1)}, "Unresolved package resource: " + name.toString()};
        return false;
    }
    if (entry->type != type && type != QTextDocument::UserResource) {
        error = {entry->origin, "The referenced object cannot serve this Qt resource type."};
        return false;
    }
    value = entry->value;
    return true;
}

} // namespace multidocument::render
