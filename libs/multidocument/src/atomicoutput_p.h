#pragma once

#include "multidocument/atomicoutput.h"
#include <QSaveFile>

namespace multidocument {

class SaveFileOutput : public AtomicOutput
{
public:
    explicit SaveFileOutput(const QString &path);

    bool open(QString &error) override;

    QIODevice &device() override;

    bool commit(QString &error) override;

    void cancel() override;

private:
    QSaveFile file;
};

} // namespace multidocument
