#ifndef METADATASERVICE_H
#define METADATASERVICE_H

#include <QObject>
#include <QProcess>
#include <QMap>
#include <QVariant>
#include <QDateTime>

/**
 * @brief Service for reading and writing media metadata using ExifTool
 * 
 * Uses ExifTool's -stay_open feature for efficient batch operations.
 */
class MetadataService : public QObject
{
    Q_OBJECT

public:
    static MetadataService& instance();
    
    // Configuration
    void setExifToolPath(const QString& path);
    QString exifToolPath() const { return m_exifToolPath; }
    bool isAvailable() const;
    
    // Read metadata
    QMap<QString, QVariant> readMetadata(const QString& filePath);
    QString readTag(const QString& filePath, const QString& tagName);
    QDateTime readDateTime(const QString& filePath);
    QSize readDimensions(const QString& filePath);
    int readDuration(const QString& filePath);  // For videos, in seconds
    
    // Write metadata
    bool writeMetadata(const QString& filePath, const QMap<QString, QVariant>& metadata);
    bool writeTag(const QString& filePath, const QString& tagName, const QString& value);
    bool writeTitle(const QString& filePath, const QString& title);
    bool writeDescription(const QString& filePath, const QString& description);
    bool writeRating(const QString& filePath, int rating);
    bool writeKeywords(const QString& filePath, const QStringList& keywords);
    
    // Sidecar files
    bool writeSidecar(const QString& filePath, const QMap<QString, QVariant>& metadata);
    QMap<QString, QVariant> readSidecar(const QString& filePath);
    QString sidecarPath(const QString& filePath) const;

signals:
    void metadataRead(const QString& filePath, const QMap<QString, QVariant>& metadata);
    void metadataWritten(const QString& filePath, bool success);
    void error(const QString& filePath, const QString& message);

private:
    MetadataService();
    ~MetadataService();
    MetadataService(const MetadataService&) = delete;
    MetadataService& operator=(const MetadataService&) = delete;
    
    QString executeExifTool(const QStringList& args);
    QStringList parseOutput(const QString& output) const;
    
    QString m_exifToolPath{"exiftool"};
    QProcess* m_exifToolProcess = nullptr;
    bool m_stayOpenMode = false;
};

#endif // METADATASERVICE_H
