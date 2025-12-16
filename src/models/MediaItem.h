#ifndef MEDIAITEM_H
#define MEDIAITEM_H

#include <QString>
#include <QDateTime>
#include <QPixmap>

/**
 * @brief Data model for a media item (image or video)
 */
class MediaItem
{
public:
    MediaItem() = default;
    
    // Getters
    qint64 id() const { return m_id; }
    QString path() const { return m_path; }
    QString type() const { return m_type; }
    QString title() const { return m_title; }
    QString description() const { return m_description; }
    int rating() const { return m_rating; }
    QDateTime createdAt() const { return m_createdAt; }
    qint64 fileSize() const { return m_fileSize; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    int duration() const { return m_duration; }
    QString hash() const { return m_hash; }
    QString thumbnailPath() const { return m_thumbnailPath; }
    QPixmap thumbnail() const { return m_thumbnail; }
    
    // Setters
    void setId(qint64 id) { m_id = id; }
    void setPath(const QString& path) { m_path = path; }
    void setType(const QString& type) { m_type = type; }
    void setTitle(const QString& title) { m_title = title; }
    void setDescription(const QString& description) { m_description = description; }
    void setRating(int rating) { m_rating = qBound(0, rating, 5); }
    void setCreatedAt(const QDateTime& dt) { m_createdAt = dt; }
    void setFileSize(qint64 size) { m_fileSize = size; }
    void setWidth(int width) { m_width = width; }
    void setHeight(int height) { m_height = height; }
    void setDuration(int duration) { m_duration = duration; }
    void setHash(const QString& hash) { m_hash = hash; }
    void setThumbnailPath(const QString& path) { m_thumbnailPath = path; }
    void setThumbnail(const QPixmap& thumbnail) { m_thumbnail = thumbnail; }
    
    // Helpers
    bool isImage() const { return m_type == "image"; }
    bool isVideo() const { return m_type == "video"; }
    QString fileName() const;
    QString extension() const;
    QString fileSizeFormatted() const;
    QString durationFormatted() const;
    QString dimensions() const;
    bool fileExists() const;

private:
    qint64 m_id = 0;
    QString m_path;
    QString m_type;
    QString m_title;
    QString m_description;
    int m_rating = 0;
    QDateTime m_createdAt;
    qint64 m_fileSize = 0;
    int m_width = 0;
    int m_height = 0;
    int m_duration = 0;
    QString m_hash;
    QString m_thumbnailPath;
    QPixmap m_thumbnail;
};

#endif // MEDIAITEM_H
