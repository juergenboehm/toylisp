#pragma once

#include "multidocument/widgets_export.h"

#include <QWidget>

class QLabel;

namespace multidocument::render {
struct DecodedImage;
}

namespace multidocument {

// One immutable content incarnation; ObjectView retains it for file undo.
class MULTIDOCUMENT_WIDGETS_EXPORT ImageView : public QWidget
{
    Q_OBJECT

public:
    ImageView(
        const multidocument::render::DecodedImage &decoded,
        const QString &path,
        QWidget *parent = nullptr);

    void setPath(const QString &path);

private:
    QLabel *info;
    QString details;
};

} // namespace multidocument
