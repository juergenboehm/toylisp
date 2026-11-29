#pragma once

#include <QWidget>

class QLabel;

namespace multidocument::render {
struct DecodedImage;
}

// One immutable content incarnation; ObjectView retains it for file undo.
class ImageView : public QWidget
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
