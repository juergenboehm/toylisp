#pragma once

#include "multidocument/sourceeditoradapter.h"
#include <memory>
#include <QObject>
#include <QPointer>
#include <QWidget>

namespace multidocument::detail {

// Content-owned QObject attachment; the widget is parented to the UI stack.
// No shared pointer back to the owning content, so discarded redo can free it.
class ObjectView : public QObject
{
    Q_OBJECT

public:
    ObjectView(
        const std::shared_ptr<multidocument::ObjectSession> &content,
        QWidget &page,
        std::unique_ptr<multidocument::SourceEditorAdapter> editor = {});

    ~ObjectView() override;

    QWidget *widget() const;

    QPlainTextEdit *textEditor() const;

    multidocument::SourceEditorAdapter *editorAdapter() const;

    std::shared_ptr<multidocument::ObjectSession> content() const;

    void activate();

signals:
    void invalidated();

private:
    std::weak_ptr<multidocument::ObjectSession> source;
    QPointer<QWidget> page;
    std::unique_ptr<multidocument::SourceEditorAdapter> editor;
};

} // namespace multidocument::detail
