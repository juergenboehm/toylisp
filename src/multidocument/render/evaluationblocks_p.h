#pragma once

#include "source.h"
#include "storedevaluation.h"
#include <QHash>

namespace multidocument::render {

struct StoredBlock
{
    int end = 0;
    std::shared_ptr<const StoredEvaluation> evaluation;
    bool standaloneVerse = false;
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
