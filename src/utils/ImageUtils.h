#ifndef IMAGEUTILS_H
#define IMAGEUTILS_H

#include <QImage>
#include <QSize>
#include <QString>

/**
 * @brief Image processing utilities
 */
namespace ImageUtils
{
    // Image loading with auto-rotate
    QImage loadImage(const QString& filePath, const QSize& maxSize = QSize());
    
    // Thumbnail generation
    QImage createThumbnail(const QImage& image, const QSize& size);
    QImage createThumbnail(const QString& filePath, const QSize& size);
    
    // Image info
    QSize getImageDimensions(const QString& filePath);
    QString getImageFormat(const QString& filePath);
    
    // Transform
    QImage rotateImage(const QImage& image, int degrees);
    QImage flipImage(const QImage& image, bool horizontal);
}

#endif // IMAGEUTILS_H
