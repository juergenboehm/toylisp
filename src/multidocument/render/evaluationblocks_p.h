#pragma once

#include "multidocument/source.h"
#include "storedevaluation.h"
#include <QHash>

namespace multidocument::render {

struct StoredBlock
{
    int end = 0;
    std::shared_ptr<const StoredEvaluation> evaluation;
};

class StoredEvaluationIndex
{
public:
    explicit StoredEvaluationIndex(const SourceInput &source);

    const StoredBlock *at(int offset) const;

private:
    static QString withoutFinalSeparator(QString text);

    QHash<int, StoredBlock> blocks;
};

} // namespace multidocument::render
