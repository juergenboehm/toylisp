#pragma once

#include "multidocument/widgets_export.h"
#include "objectsession.h"
#include <QPlainTextEdit>
#include <QPointer>

namespace multidocument {

// Owns the editor widget, borrows its content/document through a weak reference.
// A content-owned view attachment owns this adapter; no strong cycle is formed.
class MULTIDOCUMENT_WIDGETS_EXPORT SourceEditorAdapter : public QObject
{
    Q_OBJECT

public:
    SourceEditorAdapter(QPlainTextEdit &editor, const std::shared_ptr<ObjectSession> &content);

    ~SourceEditorAdapter() override;

    QPlainTextEdit *editor() const;

    std::shared_ptr<ObjectSession> content() const;

    void activate();

    virtual void cancelPendingWork();

    virtual void setTextPointSize(qreal pointSize);

    virtual void resetTextSize();

private:
    QPointer<QPlainTextEdit> widget;
    std::weak_ptr<ObjectSession> source;
    qreal normalPointSize;
};

} // namespace multidocument
