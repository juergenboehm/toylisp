#pragma once

#include <QtTest>

class RenderContractTests : public QObject
{
    Q_OBJECT

private slots:
    void successAndOwnership();

    void htmlPipelineAndLifetime();

    void htmlErrorsPreserveResult();

    void publicImageDecoder();

    void explicitProfile();

    void failuresPreserveOutput_data();

    void failuresPreserveOutput();
};
