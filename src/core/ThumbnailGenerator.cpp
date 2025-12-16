#include "ThumbnailGenerator.h"
#include "MediaScanner.h"
#include "Settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QProcess>
#include <QCryptographicHash>
#include <QtConcurrent>
#include <QDebug>

ThumbnailGenerator& ThumbnailGenerator::instance()
{
    static ThumbnailGenerator instance;
    return instance;
}

ThumbnailGenerator::ThumbnailGenerator()
    : QObject(nullptr)
    , m_memoryCache(500) // Cache up to 500 thumbnails in memory
{
    m_cachePath = Settings::instance().thumbnailCachePath();
    m_ffmpegPath = Settings::instance().ffmpegPath();
    
    // Use up to 4 threads for thumbnail generation
    m_threadPool.setMaxThreadCount(4);
}

void ThumbnailGenerator::setThumbnailSize(const QSize& size)
{
    m_thumbnailSize = size;
}

void ThumbnailGenerator::setCachePath(const QString& path)
{
    m_cachePath = path;
    QDir().mkpath(m_cachePath);
}

QPixmap ThumbnailGenerator::getThumbnailCached(const QString& filePath)
{
    // Check memory cache first
    {
        QMutexLocker locker(&m_cacheMutex);
        if (m_memoryCache.contains(filePath)) {
            return *m_memoryCache.object(filePath);
        }
    }
    
    // Check disk cache
    QString cachePath = thumbnailCachePath(filePath);
    if (QFile::exists(cachePath)) {
        QPixmap thumbnail(cachePath);
        if (!thumbnail.isNull()) {
            QMutexLocker locker(&m_cacheMutex);
            m_memoryCache.insert(filePath, new QPixmap(thumbnail));
            return thumbnail;
        }
    }
    
    return QPixmap();
}

QPixmap ThumbnailGenerator::getThumbnail(const QString& filePath)
{
    // Try cache first
    QPixmap cached = getThumbnailCached(filePath);
    if (!cached.isNull()) {
        return cached;
    }
    
    // Generate new thumbnail
    QPixmap thumbnail;
    if (MediaScanner::isImage(filePath)) {
        thumbnail = generateImageThumbnail(filePath);
    } else if (MediaScanner::isVideo(filePath)) {
        thumbnail = generateVideoThumbnail(filePath);
    }
    
    if (!thumbnail.isNull()) {
        // Save to disk cache
        QString cachePath = thumbnailCachePath(filePath);
        QDir().mkpath(QFileInfo(cachePath).absolutePath());
        thumbnail.save(cachePath, "PNG");
        
        // Add to memory cache
        QMutexLocker locker(&m_cacheMutex);
        m_memoryCache.insert(filePath, new QPixmap(thumbnail));
    }
    
    return thumbnail;
}

void ThumbnailGenerator::generateAsync(const QString& filePath)
{
    QtConcurrent::run(&m_threadPool, [this, filePath]() {
        QPixmap thumbnail = getThumbnail(filePath);
        if (!thumbnail.isNull()) {
            emit thumbnailReady(filePath, thumbnail);
        } else {
            emit thumbnailError(filePath, "Failed to generate thumbnail");
        }
    });
}

void ThumbnailGenerator::generateBatch(const QStringList& filePaths)
{
    int total = filePaths.size();
    int current = 0;
    
    for (const QString& filePath : filePaths) {
        QtConcurrent::run(&m_threadPool, [this, filePath, &current, total]() {
            QPixmap thumbnail = getThumbnail(filePath);
            current++;
            emit batchProgress(current, total);
            
            if (!thumbnail.isNull()) {
                emit thumbnailReady(filePath, thumbnail);
            }
        });
    }
    
    // Wait for completion in background
    QtConcurrent::run([this, &current, total]() {
        while (current < total) {
            QThread::msleep(100);
        }
        emit batchComplete();
    });
}

QPixmap ThumbnailGenerator::generateImageThumbnail(const QString& filePath)
{
    QImageReader reader(filePath);
    reader.setAutoTransform(true);
    
    // Set scale for efficient loading
    QSize originalSize = reader.size();
    if (originalSize.isValid()) {
        QSize scaledSize = originalSize.scaled(m_thumbnailSize, Qt::KeepAspectRatio);
        reader.setScaledSize(scaledSize);
    }
    
    QImage image = reader.read();
    if (image.isNull()) {
        qWarning() << "Failed to read image:" << filePath << reader.errorString();
        return QPixmap();
    }
    
    // Scale if needed (in case scaled read didn't work)
    if (image.width() > m_thumbnailSize.width() || image.height() > m_thumbnailSize.height()) {
        image = image.scaled(m_thumbnailSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    
    return QPixmap::fromImage(image);
}

QPixmap ThumbnailGenerator::generateVideoThumbnail(const QString& filePath)
{
    QString outputPath = thumbnailCachePath(filePath);
    QDir().mkpath(QFileInfo(outputPath).absolutePath());
    
    // Use FFmpeg to extract a frame at 5% into the video
    QProcess ffmpeg;
    QStringList args = {
        "-y",                           // Overwrite output
        "-ss", "00:00:02",              // Seek to 2 seconds
        "-i", filePath,                 // Input file
        "-vframes", "1",                // Extract 1 frame
        "-vf", QString("scale=%1:%2:force_original_aspect_ratio=decrease")
                   .arg(m_thumbnailSize.width())
                   .arg(m_thumbnailSize.height()),
        "-f", "image2",                 // Output format
        outputPath                      // Output file
    };
    
    ffmpeg.start(m_ffmpegPath, args);
    if (!ffmpeg.waitForFinished(10000)) { // 10 second timeout
        qWarning() << "FFmpeg timeout for:" << filePath;
        ffmpeg.kill();
        return QPixmap();
    }
    
    if (ffmpeg.exitCode() != 0) {
        // Try at the start if seeking failed
        args[1] = "00:00:00";
        ffmpeg.start(m_ffmpegPath, args);
        if (!ffmpeg.waitForFinished(10000) || ffmpeg.exitCode() != 0) {
            qWarning() << "FFmpeg failed for:" << filePath;
            qWarning() << ffmpeg.readAllStandardError();
            return QPixmap();
        }
    }
    
    QPixmap thumbnail(outputPath);
    return thumbnail;
}

QString ThumbnailGenerator::thumbnailCachePath(const QString& filePath) const
{
    QString hash = fileHash(filePath);
    // Use first 2 chars as subdirectory for better filesystem performance
    return m_cachePath + "/" + hash.left(2) + "/" + hash + ".png";
}

QString ThumbnailGenerator::fileHash(const QString& filePath) const
{
    QFileInfo info(filePath);
    QString toHash = filePath + QString::number(info.size()) + 
                     info.lastModified().toString(Qt::ISODate);
    
    return QCryptographicHash::hash(toHash.toUtf8(), QCryptographicHash::Md5).toHex();
}

void ThumbnailGenerator::clearCache()
{
    QMutexLocker locker(&m_cacheMutex);
    m_memoryCache.clear();
}

void ThumbnailGenerator::clearDiskCache()
{
    QDir cacheDir(m_cachePath);
    cacheDir.removeRecursively();
    cacheDir.mkpath(".");
}

qint64 ThumbnailGenerator::diskCacheSize() const
{
    qint64 size = 0;
    QDirIterator it(m_cachePath, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        size += it.fileInfo().size();
    }
    return size;
}
