#ifndef THUMBNAILGENERATOR_H
#define THUMBNAILGENERATOR_H

#include <QObject>
#include <QPixmap>
#include <QSize>
#include <QCache>
#include <QMutex>
#include <QThreadPool>

class MediaItem;

/**
 * @brief Generates and caches thumbnails for media files
 * 
 * Uses Qt for image thumbnails and FFmpeg for video thumbnails.
 * Thumbnails are cached both in memory and on disk.
 */
class ThumbnailGenerator : public QObject
{
    Q_OBJECT

public:
    static ThumbnailGenerator& instance();
    
    // Configuration
    void setThumbnailSize(const QSize& size);
    QSize thumbnailSize() const { return m_thumbnailSize; }
    void setCachePath(const QString& path);
    QString cachePath() const { return m_cachePath; }
    
    // Generation
    QPixmap getThumbnail(const QString& filePath);
    QPixmap getThumbnailCached(const QString& filePath);
    void generateAsync(const QString& filePath);
    void generateBatch(const QStringList& filePaths);
    
    // Cache management
    void clearCache();
    void clearDiskCache();
    qint64 diskCacheSize() const;
    
    // For video thumbnails
    void setFfmpegPath(const QString& path) { m_ffmpegPath = path; }

signals:
    void thumbnailReady(const QString& filePath, const QPixmap& thumbnail);
    void thumbnailError(const QString& filePath, const QString& error);
    void batchProgress(int current, int total);
    void batchComplete();

private:
    ThumbnailGenerator();
    ~ThumbnailGenerator() = default;
    ThumbnailGenerator(const ThumbnailGenerator&) = delete;
    ThumbnailGenerator& operator=(const ThumbnailGenerator&) = delete;
    
    QPixmap generateImageThumbnail(const QString& filePath);
    QPixmap generateVideoThumbnail(const QString& filePath);
    QString thumbnailCachePath(const QString& filePath) const;
    QString fileHash(const QString& filePath) const;
    
    QSize m_thumbnailSize{256, 256};
    QString m_cachePath;
    QString m_ffmpegPath{"ffmpeg"};
    
    QCache<QString, QPixmap> m_memoryCache;
    QMutex m_cacheMutex;
    QThreadPool m_threadPool;
};

#endif // THUMBNAILGENERATOR_H
