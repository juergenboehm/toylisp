#include "objectview_p.h"

namespace multidocument::detail {

ObjectView::ObjectView(
    const std::shared_ptr<multidocument::ObjectSession> &content,
    QWidget &page,
    std::unique_ptr<multidocument::SourceEditorAdapter> editor)
    : QObject(content.get())
    , source(content)
    , page(&page)
    , editor(std::move(editor))
{
    connect(content.get(), &multidocument::ObjectSession::invalidated, this, [this] {
        emit invalidated();
    });
}

ObjectView::~ObjectView()
{
    if (editor) {
        editor->cancelPendingWork();
        editor.reset();
    }
    delete page.data();
}

QWidget *ObjectView::widget() const
{
    return page.data();
}

QPlainTextEdit *ObjectView::textEditor() const
{
    return editor ? editor->editor() : nullptr;
}

multidocument::SourceEditorAdapter *ObjectView::editorAdapter() const
{
    return editor.get();
}

std::shared_ptr<multidocument::ObjectSession> ObjectView::content() const
{
    return source.lock();
}

void ObjectView::activate()
{
    if (editor)
        editor->activate();
}

} // namespace multidocument::detail
