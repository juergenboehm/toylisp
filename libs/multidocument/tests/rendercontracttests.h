#pragma once

#include <QtTest>

class RenderContractTests : public QObject
{
    Q_OBJECT

private slots:
    void successAndOwnership();

    void explicitProfile();

    void failuresPreserveOutput_data();

    void failuresPreserveOutput();
};
