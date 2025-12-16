#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <QString>
#include <QStringList>
#include <QByteArray>

/**
 * @brief File utility functions
 */
namespace FileUtils
{
    // File hash for duplicate detection
    QString calculateFileHash(const QString& filePath);
    
    // File type detection
    bool isImageFile(const QString& filePath);
    bool isVideoFile(const QString& filePath);
    bool isSupportedFile(const QString& filePath);
    
    // File operations
    bool copyFile(const QString& source, const QString& destination);
    bool moveFile(const QString& source, const QString& destination);
    bool deleteFile(const QString& filePath);
    
    // Path utilities
    QString normalizePath(const QString& path);
    QString getUniqueFileName(const QString& directory, const QString& baseName, const QString& extension);
    
    // Size formatting
    QString formatFileSize(qint64 bytes);
}

#endif // FILEUTILS_H
