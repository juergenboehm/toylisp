#include "multidocument/sourceeditoradapter.h"

#include <cmath>
#include <QFontMetricsF>

namespace multidocument {

SourceEditorAdapter::SourceEditorAdapter(
    QPlainTextEdit &editor, const std::shared_ptr<ObjectSession> &content)
    : widget(&editor)
    , source(content)
    , normalPointSize(editor.font().pointSizeF() > 0 ? editor.font().pointSizeF() : 12.0)
{
    editor.setReadOnly(!content || !content->isActive());
    if (content) {
        connect(content.get(), &ObjectSession::invalidated, this, [this] {
            if (widget)
                widget->setReadOnly(true);
            cancelPendingWork();
        });
    }
}

SourceEditorAdapter::~SourceEditorAdapter()
{
    delete widget.data();
}

QPlainTextEdit *SourceEditorAdapter::editor() const
{
    return widget.data();
}

std::shared_ptr<ObjectSession> SourceEditorAdapter::content() const
{
    return source.lock();
}

void SourceEditorAdapter::activate()
{
    const auto content = source.lock();
    if (widget)
        widget->setReadOnly(!content || !content->isActive());
}

void SourceEditorAdapter::cancelPendingWork() {}

void SourceEditorAdapter::setTextPointSize(qreal pointSize)
{
    if (!widget || !std::isfinite(pointSize))
        return;
    auto font = widget->font();
    font.setPointSizeF(qBound(1.0, pointSize, 96.0));
    widget->setFont(font);
    widget->setTabStopDistance(QFontMetricsF(font).horizontalAdvance(' ') * 4);
}

void SourceEditorAdapter::resetTextSize()
{
    setTextPointSize(normalPointSize);
}

} // namespace multidocument
