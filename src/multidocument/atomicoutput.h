#pragma once

#include <functional>
#include <memory>
#include <QIODevice>
#include <QString>

namespace multidocument {

// An opened staging file must only replace its destination on successful commit.
// Destruction and cancel must discard uncommitted contents.
class AtomicOutput
{
public:
    virtual ~AtomicOutput();

    virtual bool open(QString &error) = 0;

    virtual QIODevice &device() = 0;

    virtual bool commit(QString &error) = 0;

    virtual void cancel() = 0;
};

using AtomicOutputFactory = std::function<std::unique_ptr<AtomicOutput>(const QString &)>;

std::unique_ptr<AtomicOutput> createAtomicOutput(const QString &path);

} // namespace multidocument
