#include "MetadataService.h"
#include "Settings.h"

#include <QFileInfo>
#include <QDir>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>

MetadataService& MetadataService::instance()
{
    static MetadataService instance;
    return instance;
}

MetadataService::MetadataService()
    : QObject(nullptr)
{
    m_exifToolPath = Settings::instance().exifToolPath();
}

MetadataService::~MetadataService()
{
    if (m_exifToolProcess) {
        m_exifToolProcess->kill();
        m_exifToolProcess->waitForFinished();
        delete m_exifToolProcess;
    }
}

void MetadataService::setExifToolPath(const QString& path)
{
    m_exifToolPath = path;
}

bool MetadataService::isAvailable() const
{
    QProcess process;
    process.start(m_exifToolPath, {"-ver"});
    if (process.waitForFinished(5000)) {
        return process.exitCode() == 0;
    }
    return false;
}

QString MetadataService::executeExifTool(const QStringList& args)
{
    QProcess process;
    process.start(m_exifToolPath, args);
    
    if (!process.waitForFinished(30000)) {
        qWarning() << "ExifTool timeout";
        process.kill();
        return QString();
    }
    
    if (process.exitCode() != 0) {
        QString error = process.readAllStandardError();
        if (!error.isEmpty()) {
            qWarning() << "ExifTool error:" << error;
        }
    }
    
    return QString::fromUtf8(process.readAllStandardOutput());
}

QMap<QString, QVariant> MetadataService::readMetadata(const QString& filePath)
{
    QMap<QString, QVariant> metadata;
    
    if (!QFile::exists(filePath)) {
        emit error(filePath, "File not found");
        return metadata;
    }
    
    // Get all metadata in key=value format
    QStringList args = {
        "-s",           // Short tag names
        "-sep", ",",    // Separator for lists
        filePath
    };
    
    QString output = executeExifTool(args);
    
    // Parse output
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    static QRegularExpression lineRe("^([^:]+):\\s*(.*)$");
    
    for (const QString& line : lines) {
        QRegularExpressionMatch match = lineRe.match(line.trimmed());
        if (match.hasMatch()) {
            QString key = match.captured(1).trimmed();
            QString value = match.captured(2).trimmed();
            metadata[key] = value;
        }
    }
    
    emit metadataRead(filePath, metadata);
    return metadata;
}

QString MetadataService::readTag(const QString& filePath, const QString& tagName)
{
    QStringList args = {
        "-s3",          // Values only
        QString("-%1").arg(tagName),
        filePath
    };
    
    return executeExifTool(args).trimmed();
}

QDateTime MetadataService::readDateTime(const QString& filePath)
{
    // Try various date tags in order of preference
    QStringList dateTags = {
        "DateTimeOriginal",
        "CreateDate",
        "ModifyDate",
        "FileModifyDate"
    };
    
    for (const QString& tag : dateTags) {
        QString dateStr = readTag(filePath, tag);
        if (!dateStr.isEmpty()) {
            // Parse EXIF date format: "YYYY:MM:DD HH:MM:SS"
            QDateTime dt = QDateTime::fromString(dateStr, "yyyy:MM:dd HH:mm:ss");
            if (dt.isValid()) {
                return dt;
            }
            // Try ISO format
            dt = QDateTime::fromString(dateStr, Qt::ISODate);
            if (dt.isValid()) {
                return dt;
            }
        }
    }
    
    // Fall back to file modification time
    return QFileInfo(filePath).lastModified();
}

QSize MetadataService::readDimensions(const QString& filePath)
{
    QString width = readTag(filePath, "ImageWidth");
    QString height = readTag(filePath, "ImageHeight");
    
    if (width.isEmpty() || height.isEmpty()) {
        // Try video dimensions
        width = readTag(filePath, "SourceImageWidth");
        height = readTag(filePath, "SourceImageHeight");
    }
    
    if (!width.isEmpty() && !height.isEmpty()) {
        return QSize(width.toInt(), height.toInt());
    }
    
    return QSize();
}

int MetadataService::readDuration(const QString& filePath)
{
    QString duration = readTag(filePath, "Duration");
    
    if (duration.isEmpty()) {
        return 0;
    }
    
    // Duration might be in various formats: "0:05:23", "5.23 s", etc.
    static QRegularExpression timeRe("(\\d+):(\\d+):(\\d+)");
    QRegularExpressionMatch match = timeRe.match(duration);
    
    if (match.hasMatch()) {
        int hours = match.captured(1).toInt();
        int minutes = match.captured(2).toInt();
        int seconds = match.captured(3).toInt();
        return hours * 3600 + minutes * 60 + seconds;
    }
    
    // Try seconds format
    static QRegularExpression secRe("([\\d.]+)\\s*s");
    match = secRe.match(duration);
    if (match.hasMatch()) {
        return static_cast<int>(match.captured(1).toDouble());
    }
    
    return 0;
}

bool MetadataService::writeMetadata(const QString& filePath, 
                                     const QMap<QString, QVariant>& metadata)
{
    QStringList args = {"-overwrite_original"};
    
    for (auto it = metadata.begin(); it != metadata.end(); ++it) {
        args << QString("-%1=%2").arg(it.key(), it.value().toString());
    }
    args << filePath;
    
    QString output = executeExifTool(args);
    bool success = output.contains("1 image files updated") || 
                   output.contains("1 files updated");
    
    emit metadataWritten(filePath, success);
    return success;
}

bool MetadataService::writeTag(const QString& filePath, 
                                const QString& tagName, 
                                const QString& value)
{
    QMap<QString, QVariant> metadata;
    metadata[tagName] = value;
    return writeMetadata(filePath, metadata);
}

bool MetadataService::writeTitle(const QString& filePath, const QString& title)
{
    QMap<QString, QVariant> metadata;
    metadata["Title"] = title;
    metadata["XMP-dc:Title"] = title;
    return writeMetadata(filePath, metadata);
}

bool MetadataService::writeDescription(const QString& filePath, const QString& description)
{
    QMap<QString, QVariant> metadata;
    metadata["Description"] = description;
    metadata["XMP-dc:Description"] = description;
    metadata["Caption-Abstract"] = description;
    return writeMetadata(filePath, metadata);
}

bool MetadataService::writeRating(const QString& filePath, int rating)
{
    rating = qBound(0, rating, 5);
    QMap<QString, QVariant> metadata;
    metadata["Rating"] = rating;
    metadata["XMP-xmp:Rating"] = rating;
    return writeMetadata(filePath, metadata);
}

bool MetadataService::writeKeywords(const QString& filePath, const QStringList& keywords)
{
    QStringList args = {"-overwrite_original"};
    
    // Clear existing keywords first
    args << "-Keywords=";
    args << "-Subject=";
    
    // Add new keywords
    for (const QString& keyword : keywords) {
        args << QString("-Keywords+=%1").arg(keyword);
        args << QString("-Subject+=%1").arg(keyword);
    }
    
    args << filePath;
    
    QString output = executeExifTool(args);
    return output.contains("1 image files updated") || 
           output.contains("1 files updated");
}

QString MetadataService::sidecarPath(const QString& filePath) const
{
    QFileInfo info(filePath);
    return info.absolutePath() + "/" + info.completeBaseName() + ".xmp";
}

bool MetadataService::writeSidecar(const QString& filePath, 
                                    const QMap<QString, QVariant>& metadata)
{
    QString xmpPath = sidecarPath(filePath);
    
    QStringList args = {
        "-o", xmpPath,
        "-XMP:all"
    };
    
    for (auto it = metadata.begin(); it != metadata.end(); ++it) {
        args << QString("-XMP-%1=%2").arg(it.key(), it.value().toString());
    }
    args << filePath;
    
    executeExifTool(args);
    return QFile::exists(xmpPath);
}

QMap<QString, QVariant> MetadataService::readSidecar(const QString& filePath)
{
    QString xmpPath = sidecarPath(filePath);
    
    if (!QFile::exists(xmpPath)) {
        return QMap<QString, QVariant>();
    }
    
    return readMetadata(xmpPath);
}
