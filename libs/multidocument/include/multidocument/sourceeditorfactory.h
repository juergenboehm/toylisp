#pragma once

#include "sourceeditoradapter.h"

namespace multidocument {

// Borrowed for the synchronous factory call. Never initialize or replace source text.
struct MULTIDOCUMENT_WIDGETS_EXPORT SourceEditorRequest
{
    QTextDocument &document;
    std::shared_ptr<ObjectSession> content;
    ObjectMetadata metadata;
    QWidget *parent = nullptr;
};

class MULTIDOCUMENT_WIDGETS_EXPORT SourceEditorFactory
{
public:
    virtual ~SourceEditorFactory();

    // Prepares the plain layout once and validates the returned binding.
    std::unique_ptr<SourceEditorAdapter> create(
        const std::shared_ptr<ObjectSession> &content,
        const ObjectMetadata &metadata,
        QWidget *parent,
        QString &error) const;

protected:
    virtual std::unique_ptr<SourceEditorAdapter> build(
        const SourceEditorRequest &request, QString &error) const = 0;
};

class MULTIDOCUMENT_WIDGETS_EXPORT PlainTextEditorFactory final : public SourceEditorFactory
{
protected:
    std::unique_ptr<SourceEditorAdapter> build(
        const SourceEditorRequest &request, QString &error) const override;
};

} // namespace multidocument
