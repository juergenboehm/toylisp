#pragma once

#include <QJsonObject>
#include <QObject>

class MultiDocumentTests : public QObject
{
    Q_OBJECT

private:
    static QJsonObject validManifestJson();

private slots:
    void quaZipDependency();

    void newDocument();

    void objectsAndSelections();

    void rejectedMutationsPreserveState();

    void manifestRoundTrip();

    void unselectedManifest();

    void invalidManifest_data();

    void invalidManifest();

    void manifestLimits();

    void payloadLimits();

    void canonicalPaths_data();

    void canonicalPaths();

    void relativePaths_data();

    void relativePaths();
};
