#include "MediaScanner.h"
#include "Database.h"

#include <QDir>
#include <QFileInfo>
#include <QDirIterator>
#include <QtConcurrent>
#include <QDebug>

MediaScanner::MediaScanner(QObject* parent)
    : QObject(parent)
{
}

MediaScanner::~MediaScanner()
{
    cancel();
}

QStringList MediaScanner::supportedImageFormats()
{
    return {"jpg", "jpeg", "png", "heic", "heif", "webp", "bmp", "gif", "tiff", "tif"};
}

QStringList MediaScanner::supportedVideoFormats()
{
    return {"mp4", "mkv", "avi", "mov", "wmv", "flv", "webm", "m4v", "3gp"};
}

QStringList MediaScanner::supportedFormats()
{
    return supportedImageFormats() + supportedVideoFormats();
}

bool MediaScanner::isSupported(const QString& filePath)
{
    QString ext = QFileInfo(filePath).suffix().toLower();
    return supportedFormats().contains(ext);
}

bool MediaScanner::isImage(const QString& filePath)
{
    QString ext = QFileInfo(filePath).suffix().toLower();
    return supportedImageFormats().contains(ext);
}

bool MediaScanner::isVideo(const QString& filePath)
{
    QString ext = QFileInfo(filePath).suffix().toLower();
    return supportedVideoFormats().contains(ext);
}

QString MediaScanner::mediaType(const QString& filePath)
{
    if (isImage(filePath)) return "image";
    if (isVideo(filePath)) return "video";
    return "unknown";
}

void MediaScanner::scanFolder(const QString& path)
{
    scanFolders(QStringList() << path);
}

void MediaScanner::scanFolders(const QStringList& paths)
{
    if (m_scanning.load()) {
        qWarning() << "Scan already in progress";
        return;
    }
    
    m_scanning.store(true);
    m_cancelRequested.store(false);
    m_scannedCount.store(0);
    m_totalCount.store(0);
    
    emit started();
    
    // Run scanning in a separate thread
    QtConcurrent::run([this, paths]() {
        QStringList allFiles;
        
        // First pass: discover all files
        for (const QString& path : paths) {
            if (m_cancelRequested.load()) break;
            QDir dir(path);
            if (!dir.exists()) {
                emit error(QString("Directory not found: %1").arg(path));
                continue;
            }
            scanDirectory(path, allFiles);
        }
        
        if (m_cancelRequested.load()) {
            m_scanning.store(false);
            emit cancelled();
            return;
        }
        
        m_totalCount.store(allFiles.size());
        
        // Second pass: process files
        Database& db = Database::instance();
        db.beginTransaction();
        
        int batchSize = 100;
        int processed = 0;
        
        for (const QString& filePath : allFiles) {
            if (m_cancelRequested.load()) break;
            
            // Skip if already in database
            if (!db.mediaItemExists(filePath)) {
                QString type = mediaType(filePath);
                QFileInfo info(filePath);
                
                db.insertMediaItem(
                    filePath,
                    type,
                    info.baseName(),  // title
                    QString(),        // description
                    0,                // rating
                    info.birthTime().isValid() ? info.birthTime() : info.lastModified()
                );
                
                emit fileFound(filePath, type);
            }
            
            processed++;
            m_scannedCount.store(processed);
            
            // Emit progress every batch
            if (processed % batchSize == 0 || processed == allFiles.size()) {
                emit progress(processed, allFiles.size());
            }
        }
        
        if (m_cancelRequested.load()) {
            db.rollbackTransaction();
            m_scanning.store(false);
            emit cancelled();
            return;
        }
        
        db.commitTransaction();
        m_scanning.store(false);
        emit finished(allFiles.size());
    });
}

void MediaScanner::scanDirectory(const QString& path, QStringList& foundFiles)
{
    QDirIterator it(path, 
                    QDir::Files | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    
    while (it.hasNext()) {
        if (m_cancelRequested.load()) break;
        
        QString filePath = it.next();
        
        // Check if already scanned
        {
            QMutexLocker locker(&m_mutex);
            if (m_scannedPaths.contains(filePath)) {
                continue;
            }
            m_scannedPaths.insert(filePath);
        }
        
        // Check if supported format
        if (isSupported(filePath)) {
            foundFiles.append(filePath);
        }
    }
}

void MediaScanner::cancel()
{
    m_cancelRequested.store(true);
}
