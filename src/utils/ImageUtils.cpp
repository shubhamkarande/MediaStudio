#include "ImageUtils.h"

#include <QImageReader>
#include <QTransform>

namespace ImageUtils
{

QImage loadImage(const QString& filePath, const QSize& maxSize)
{
    QImageReader reader(filePath);
    reader.setAutoTransform(true);
    
    if (maxSize.isValid()) {
        QSize originalSize = reader.size();
        if (originalSize.isValid() && 
            (originalSize.width() > maxSize.width() || originalSize.height() > maxSize.height())) {
            QSize scaledSize = originalSize.scaled(maxSize, Qt::KeepAspectRatio);
            reader.setScaledSize(scaledSize);
        }
    }
    
    return reader.read();
}

QImage createThumbnail(const QImage& image, const QSize& size)
{
    if (image.isNull()) return QImage();
    
    return image.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QImage createThumbnail(const QString& filePath, const QSize& size)
{
    QImage image = loadImage(filePath, size);
    return createThumbnail(image, size);
}

QSize getImageDimensions(const QString& filePath)
{
    QImageReader reader(filePath);
    return reader.size();
}

QString getImageFormat(const QString& filePath)
{
    QImageReader reader(filePath);
    return QString::fromUtf8(reader.format());
}

QImage rotateImage(const QImage& image, int degrees)
{
    if (image.isNull() || degrees == 0) return image;
    
    QTransform transform;
    transform.rotate(degrees);
    return image.transformed(transform, Qt::SmoothTransformation);
}

QImage flipImage(const QImage& image, bool horizontal)
{
    if (image.isNull()) return image;
    return image.mirrored(horizontal, !horizontal);
}

} // namespace ImageUtils
