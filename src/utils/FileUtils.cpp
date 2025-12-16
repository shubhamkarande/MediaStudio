#include "FileUtils.h"
#include "core/MediaScanner.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QCryptographicHash>

namespace FileUtils
{

QString calculateFileHash(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    
    QCryptographicHash hash(QCryptographicHash::Md5);
    
    // For large files, read first and last 64KB
    qint64 fileSize = file.size();
    const qint64 chunkSize = 64 * 1024;
    
    if (fileSize <= chunkSize * 2) {
        hash.addData(&file);
    } else {
        // Read beginning
        hash.addData(file.read(chunkSize));
        
        // Read end
        file.seek(fileSize - chunkSize);
        hash.addData(file.read(chunkSize));
        
        // Include file size to reduce collision
        hash.addData(QByteArray::number(fileSize));
    }
    
    return hash.result().toHex();
}

bool isImageFile(const QString& filePath)
{
    return MediaScanner::isImage(filePath);
}

bool isVideoFile(const QString& filePath)
{
    return MediaScanner::isVideo(filePath);
}

bool isSupportedFile(const QString& filePath)
{
    return MediaScanner::isSupported(filePath);
}

bool copyFile(const QString& source, const QString& destination)
{
    // Create destination directory if needed
    QFileInfo destInfo(destination);
    QDir().mkpath(destInfo.absolutePath());
    
    return QFile::copy(source, destination);
}

bool moveFile(const QString& source, const QString& destination)
{
    QFileInfo destInfo(destination);
    QDir().mkpath(destInfo.absolutePath());
    
    return QFile::rename(source, destination);
}

bool deleteFile(const QString& filePath)
{
    return QFile::remove(filePath);
}

QString normalizePath(const QString& path)
{
    return QDir::cleanPath(QDir::toNativeSeparators(path));
}

QString getUniqueFileName(const QString& directory, const QString& baseName, const QString& extension)
{
    QString path = directory + "/" + baseName + "." + extension;
    
    if (!QFile::exists(path)) {
        return path;
    }
    
    int counter = 1;
    while (true) {
        path = QString("%1/%2_%3.%4").arg(directory, baseName).arg(counter).arg(extension);
        if (!QFile::exists(path)) {
            return path;
        }
        counter++;
    }
}

QString formatFileSize(qint64 bytes)
{
    const qint64 kb = 1024;
    const qint64 mb = kb * 1024;
    const qint64 gb = mb * 1024;
    
    if (bytes >= gb) {
        return QString::number(bytes / static_cast<double>(gb), 'f', 2) + " GB";
    } else if (bytes >= mb) {
        return QString::number(bytes / static_cast<double>(mb), 'f', 2) + " MB";
    } else if (bytes >= kb) {
        return QString::number(bytes / static_cast<double>(kb), 'f', 2) + " KB";
    }
    return QString::number(bytes) + " B";
}

} // namespace FileUtils
