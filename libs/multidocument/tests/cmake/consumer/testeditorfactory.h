#pragma once

#include <multidocument/sourceeditorfactory.h>

class FixtureEditorFactory final : public multidocument::SourceEditorFactory
{
protected:
    std::unique_ptr<multidocument::SourceEditorAdapter> build(
        const multidocument::SourceEditorRequest &request, QString &error) const override;
};
