#include "multidocument/renderdata.h"

namespace multidocument::render {

QString Diagnostic::toString() const
{
    if (message.isEmpty())
        return {};
    return QStringLiteral("%1:%2:%3: %4")
        .arg(source.path)
        .arg(source.line)
        .arg(source.column)
        .arg(message);
}

} // namespace multidocument::render
