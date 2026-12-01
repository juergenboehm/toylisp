#pragma once

#include "cmake/consumer/testsourceextension.h"
#include <QTest>

class SourceExtensionTests : public QObject
{
    Q_OBJECT

private:
    static QVector<multidocument::render::MarkupNode> fragments(
        const QVector<multidocument::render::MarkupNode> &nodes);

private slots:
    void neutralDefault();

    void activeContexts_data();

    void activeContexts();

    void protectedContexts_data();

    void protectedContexts();

    void orderedReadersAndLifetime();

    void invalidExtensions_data();

    void invalidExtensions();

    void generatedHtmlIsOpaque();

    void sourceLocations();
};
