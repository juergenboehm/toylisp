#include "objectview.h"

#include "ui/editor.h"

ObjectView::ObjectView(
    const std::shared_ptr<multidocument::ObjectSession> &content, QWidget &page, Editor *editor)
    : QObject(content.get())
    , source(content)
    , page(&page)
    , editor(editor)
{
    connect(content.get(), &multidocument::ObjectSession::invalidated, this, [this] {
        if (this->editor) {
            this->editor->cancelEvaluations();
            this->editor->cancelMacro();
            this->editor->setReadOnly(true);
        }
        emit invalidated();
    });
}

ObjectView::~ObjectView()
{
    delete page.data();
}

QWidget *ObjectView::widget() const
{
    return page.data();
}

Editor *ObjectView::textEditor() const
{
    return editor.data();
}

std::shared_ptr<multidocument::ObjectSession> ObjectView::content() const
{
    return source.lock();
}

void ObjectView::activate()
{
    if (editor)
        editor->setReadOnly(false);
}
