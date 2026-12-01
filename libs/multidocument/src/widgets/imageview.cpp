#include "multidocument/imageview.h"

#include "multidocument/imagedecoder.h"
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

namespace multidocument {

ImageView::ImageView(
    const multidocument::render::DecodedImage &decoded, const QString &path, QWidget *parent)
    : QWidget(parent)
{
    setObjectName("multiDocumentImageView");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    info = new QLabel(this);
    info->setObjectName("multiDocumentImageInfo");
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    details = tr("%1 × %2 pixels — %3 — actual size")
                  .arg(decoded.image.width())
                  .arg(decoded.image.height())
                  .arg(QString::fromLatin1(decoded.format.toUpper()));
    setPath(path);
    layout->addWidget(info);

    auto *area = new QScrollArea(this);
    area->setObjectName("multiDocumentImageScrollArea");
    area->setAlignment(Qt::AlignCenter);
    auto *image = new QLabel;
    image->setObjectName("multiDocumentImage");
    image->setPixmap(QPixmap::fromImage(decoded.image));
    image->setFixedSize(image->sizeHint());
    area->setWidget(image);
    layout->addWidget(area);
    setFocusProxy(area);
}

void ImageView::setPath(const QString &path)
{
    info->setText(path + '\n' + details);
}

} // namespace multidocument
