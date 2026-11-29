#pragma once

#include "multidocument/objectsession.h"
#include <memory>
#include <QObject>
#include <QPointer>
#include <QWidget>

class Editor;

// Content-owned QObject attachment; the widget is parented to the UI stack.
// No shared pointer back to the owning content, so discarded redo can free it.
class ObjectView : public QObject
{
    Q_OBJECT

public:
    ObjectView(
        const std::shared_ptr<multidocument::ObjectSession> &content,
        QWidget &page,
        Editor *editor = nullptr);

    ~ObjectView() override;

    QWidget *widget() const;

    Editor *textEditor() const;

    std::shared_ptr<multidocument::ObjectSession> content() const;

    void activate();

signals:
    void invalidated();

private:
    std::weak_ptr<multidocument::ObjectSession> source;
    QPointer<QWidget> page;
    QPointer<Editor> editor;
};
