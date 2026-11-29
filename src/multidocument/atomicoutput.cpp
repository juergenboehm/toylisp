#include "atomicoutput_p.h"

namespace multidocument {

AtomicOutput::~AtomicOutput() = default;

std::unique_ptr<AtomicOutput> createAtomicOutput(const QString &path)
{
    return std::make_unique<SaveFileOutput>(path);
}

SaveFileOutput::SaveFileOutput(const QString &path)
    : file(path)
{
    file.setDirectWriteFallback(false);
}

bool SaveFileOutput::open(QString &error)
{
    error.clear();
    if (file.open(QIODevice::WriteOnly))
        return true;

    error = file.errorString();
    return false;
}

QIODevice &SaveFileOutput::device()
{
    return file;
}

bool SaveFileOutput::commit(QString &error)
{
    error.clear();
    if (file.commit())
        return true;

    error = file.errorString();
    return false;
}

void SaveFileOutput::cancel()
{
    file.cancelWriting();
}

} // namespace multidocument
