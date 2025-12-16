#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVector>
#include <QDateTime>
#include <memory>

class MediaItem;
class Tag;
class Collection;

/**
 * @brief Singleton database manager for MediaStudio
 * 
 * Handles all SQLite operations including schema creation,
 * CRUD operations for media items and tags, and search queries.
 */
class Database : public QObject
{
    Q_OBJECT

public:
    static Database& instance();
    
    // Initialization
    bool initialize(const QString& dbPath);
    void close();
    bool isOpen() const;
    
    // Media Items
    qint64 insertMediaItem(const QString& path, const QString& type,
                           const QString& title = QString(),
                           const QString& description = QString(),
                           int rating = 0,
                           const QDateTime& createdAt = QDateTime());
    bool updateMediaItem(qint64 id, const QString& title,
                         const QString& description, int rating);
    bool deleteMediaItem(qint64 id);
    bool deleteMediaItemByPath(const QString& path);
    std::shared_ptr<MediaItem> getMediaItem(qint64 id);
    std::shared_ptr<MediaItem> getMediaItemByPath(const QString& path);
    QVector<std::shared_ptr<MediaItem>> getAllMediaItems();
    QVector<std::shared_ptr<MediaItem>> searchMediaItems(
        const QString& searchText = QString(),
        const QString& mediaType = QString(),
        int minRating = 0,
        const QDateTime& fromDate = QDateTime(),
        const QDateTime& toDate = QDateTime(),
        const QVector<qint64>& tagIds = QVector<qint64>()
    );
    QVector<std::shared_ptr<MediaItem>> getUntaggedMediaItems();
    int getMediaItemCount();
    bool mediaItemExists(const QString& path);
    
    // Tags
    qint64 insertTag(const QString& name);
    bool deleteTag(qint64 id);
    std::shared_ptr<Tag> getTag(qint64 id);
    std::shared_ptr<Tag> getTagByName(const QString& name);
    QVector<std::shared_ptr<Tag>> getAllTags();
    
    // Media-Tag associations
    bool addTagToMedia(qint64 mediaId, qint64 tagId);
    bool removeTagFromMedia(qint64 mediaId, qint64 tagId);
    QVector<std::shared_ptr<Tag>> getTagsForMedia(qint64 mediaId);
    QVector<std::shared_ptr<MediaItem>> getMediaForTag(qint64 tagId);
    
    // Collections
    qint64 insertCollection(std::shared_ptr<Collection> collection);
    bool updateCollection(std::shared_ptr<Collection> collection);
    bool deleteCollection(qint64 id);
    std::shared_ptr<Collection> getCollection(qint64 id);
    QVector<std::shared_ptr<Collection>> getAllCollections();
    bool addMediaToCollection(qint64 collectionId, qint64 mediaId);
    bool removeMediaFromCollection(qint64 collectionId, qint64 mediaId);
    QVector<std::shared_ptr<MediaItem>> getMediaInCollection(qint64 collectionId);
    
    // Library paths
    bool addLibraryPath(const QString& path);
    bool removeLibraryPath(const QString& path);
    QStringList getLibraryPaths();
    
    // Utility
    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();
    QString lastError() const;

signals:
    void mediaItemAdded(qint64 id);
    void mediaItemUpdated(qint64 id);
    void mediaItemDeleted(qint64 id);
    void tagAdded(qint64 id);
    void tagDeleted(qint64 id);
    void libraryPathAdded(const QString& path);
    void libraryPathRemoved(const QString& path);

private:
    Database();
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    
    bool createSchema();
    bool executeQuery(const QString& sql);
    std::shared_ptr<MediaItem> mediaItemFromQuery(QSqlQuery& query);
    
    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASE_H
