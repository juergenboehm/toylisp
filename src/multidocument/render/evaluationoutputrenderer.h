#pragma once

#include <optional>
#include <QString>

namespace multidocument::render {

// Application-side formatting of already saved output; nullopt keeps it literal.
class EvaluationOutputRenderer
{
public:
    virtual ~EvaluationOutputRenderer();

    virtual std::optional<QString> render(const QString &output) const = 0;
};

} // namespace multidocument::render
