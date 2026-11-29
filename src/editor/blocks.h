#pragma once

#include <QString>
#include <QtGui/QTextBlock>

struct EvaluationBlock
{
    bool valid = false;
    QString error;
    QString input;
    QString evaluator;
    int insertion = 0;
    int replacementEnd = 0;
    int inputMarkerStart = 0;
    int markerStart = 0;
    int endMarkerStart = 0;
    bool hasEndMarker = false;
};

EvaluationBlock locateBlock(const QTextBlock &markerBlock);
