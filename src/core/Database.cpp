#include "Database.h"
#include "models/MediaItem.h"
#include "models/Tag.h"
#include "models/Collection.h"

#include <QSqlError>
#include <QSqlRecord>
#include <QDebug>
#include <QFileInfo>

Database& Database::instance()
{
    static Database instance;
    return instance;
}

Database::Database() : QObject(nullptr)
{
}

Database::~Database()
{
    close();
}

bool Database::initialize(const QString& dbPath)
{
    if (m_db.isOpen()) {
        return true;
    }
    
    m_db = QSqlDatabase::addDatabase("QSQLITE", "MediaStudioConnection");
    m_db.setDatabaseName(dbPath);
    
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qCritical() << "Failed to open database:" << m_lastError;
        return false;
    }
    
    // Enable foreign keys
    executeQuery("PRAGMA foreign_keys = ON");
    
    // Enable WAL mode for better concurrency
    executeQuery("PRAGMA journal_mode = WAL");
    
    return createSchema();
}

void Database::close()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool Database::isOpen() const
{
    return m_db.isOpen();
}

bool Database::createSchema()
{
    QStringList schemas = {
        // Media items table
        R"(
            CREATE TABLE IF NOT EXISTS media_items (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                path TEXT UNIQUE NOT NULL,
                type TEXT NOT NULL,
                title TEXT,
                description TEXT,
                rating INTEGER DEFAULT 0,
                created_at TEXT,
                file_size INTEGER,
                width INTEGER,
                height INTEGER,
                duration INTEGER,
                hash TEXT,
                thumbnail_path TEXT,
                added_at TEXT DEFAULT CURRENT_TIMESTAMP
            )
        )",
        
        // Tags table
        R"(
            CREATE TABLE IF NOT EXISTS tags (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT UNIQUE NOT NULL,
                color TEXT DEFAULT '#808080'
            )
        )",
        
        // Media-Tags junction table
        R"(
            CREATE TABLE IF NOT EXISTS media_tags (
                media_id INTEGER NOT NULL,
                tag_id INTEGER NOT NULL,
                PRIMARY KEY (media_id, tag_id),
                FOREIGN KEY (media_id) REFERENCES media_items(id) ON DELETE CASCADE,
                FOREIGN KEY (tag_id) REFERENCES tags(id) ON DELETE CASCADE
            )
        )",
        
        // Collections table
        R"(
            CREATE TABLE IF NOT EXISTS collections (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                type INTEGER DEFAULT 0,
                icon TEXT DEFAULT '📁',
                filter_media_type TEXT,
                filter_min_rating INTEGER DEFAULT 0,
                filter_from_date TEXT,
                filter_to_date TEXT,
                created_at TEXT DEFAULT CURRENT_TIMESTAMP
            )
        )",
        
        // Collection-Media junction table (for manual collections)
        R"(
            CREATE TABLE IF NOT EXISTS collection_media (
                collection_id INTEGER NOT NULL,
                media_id INTEGER NOT NULL,
                PRIMARY KEY (collection_id, media_id),
                FOREIGN KEY (collection_id) REFERENCES collections(id) ON DELETE CASCADE,
                FOREIGN KEY (media_id) REFERENCES media_items(id) ON DELETE CASCADE
            )
        )",
        
        // Library paths table
        R"(
            CREATE TABLE IF NOT EXISTS library_paths (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                path TEXT UNIQUE NOT NULL,
                added_at TEXT DEFAULT CURRENT_TIMESTAMP
            )
        )",
        
        // Indexes for performance
        "CREATE INDEX IF NOT EXISTS idx_media_path ON media_items(path)",
        "CREATE INDEX IF NOT EXISTS idx_media_type ON media_items(type)",
        "CREATE INDEX IF NOT EXISTS idx_media_rating ON media_items(rating)",
        "CREATE INDEX IF NOT EXISTS idx_media_created ON media_items(created_at)",
        "CREATE INDEX IF NOT EXISTS idx_tags_name ON tags(name)",
        "CREATE INDEX IF NOT EXISTS idx_media_hash ON media_items(hash)"
    };
    
    for (const QString& sql : schemas) {
        if (!executeQuery(sql)) {
            return false;
        }
    }
    
    return true;
}

bool Database::executeQuery(const QString& sql)
{
    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        m_lastError = query.lastError().text();
        qCritical() << "SQL Error:" << m_lastError << "\nQuery:" << sql;
        return false;
    }
    return true;
}

// Media Items CRUD

qint64 Database::insertMediaItem(const QString& path, const QString& type,
                                  const QString& title, const QString& description,
                                  int rating, const QDateTime& createdAt)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO media_items (path, type, title, description, rating, created_at)
        VALUES (:path, :type, :title, :description, :rating, :created_at)
    )");
    
    query.bindValue(":path", path);
    query.bindValue(":type", type);
    query.bindValue(":title", title.isEmpty() ? QFileInfo(path).baseName() : title);
    query.bindValue(":description", description);
    query.bindValue(":rating", rating);
    query.bindValue(":created_at", createdAt.isValid() ? createdAt.toString(Qt::ISODate) : QString());
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qWarning() << "Failed to insert media item:" << m_lastError;
        return -1;
    }
    
    qint64 id = query.lastInsertId().toLongLong();
    emit mediaItemAdded(id);
    return id;
}

bool Database::updateMediaItem(qint64 id, const QString& title,
                                const QString& description, int rating)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE media_items 
        SET title = :title, description = :description, rating = :rating
        WHERE id = :id
    )");
    
    query.bindValue(":id", id);
    query.bindValue(":title", title);
    query.bindValue(":description", description);
    query.bindValue(":rating", rating);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    emit mediaItemUpdated(id);
    return true;
}

bool Database::deleteMediaItem(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM media_items WHERE id = :id");
    query.bindValue(":id", id);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    emit mediaItemDeleted(id);
    return true;
}

bool Database::deleteMediaItemByPath(const QString& path)
{
    auto item = getMediaItemByPath(path);
    if (item) {
        return deleteMediaItem(item->id());
    }
    return false;
}

std::shared_ptr<MediaItem> Database::mediaItemFromQuery(QSqlQuery& query)
{
    auto item = std::make_shared<MediaItem>();
    item->setId(query.value("id").toLongLong());
    item->setPath(query.value("path").toString());
    item->setType(query.value("type").toString());
    item->setTitle(query.value("title").toString());
    item->setDescription(query.value("description").toString());
    item->setRating(query.value("rating").toInt());
    item->setCreatedAt(QDateTime::fromString(query.value("created_at").toString(), Qt::ISODate));
    item->setFileSize(query.value("file_size").toLongLong());
    item->setWidth(query.value("width").toInt());
    item->setHeight(query.value("height").toInt());
    item->setDuration(query.value("duration").toInt());
    item->setHash(query.value("hash").toString());
    item->setThumbnailPath(query.value("thumbnail_path").toString());
    return item;
}

std::shared_ptr<MediaItem> Database::getMediaItem(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM media_items WHERE id = :id");
    query.bindValue(":id", id);
    
    if (query.exec() && query.next()) {
        return mediaItemFromQuery(query);
    }
    return nullptr;
}

std::shared_ptr<MediaItem> Database::getMediaItemByPath(const QString& path)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM media_items WHERE path = :path");
    query.bindValue(":path", path);
    
    if (query.exec() && query.next()) {
        return mediaItemFromQuery(query);
    }
    return nullptr;
}

QVector<std::shared_ptr<MediaItem>> Database::getAllMediaItems()
{
    QVector<std::shared_ptr<MediaItem>> items;
    QSqlQuery query(m_db);
    query.exec("SELECT * FROM media_items ORDER BY created_at DESC");
    
    while (query.next()) {
        items.append(mediaItemFromQuery(query));
    }
    return items;
}

QVector<std::shared_ptr<MediaItem>> Database::searchMediaItems(
    const QString& searchText, const QString& mediaType,
    int minRating, const QDateTime& fromDate,
    const QDateTime& toDate, const QVector<qint64>& tagIds)
{
    QVector<std::shared_ptr<MediaItem>> items;
    QString sql = "SELECT DISTINCT m.* FROM media_items m";
    QStringList conditions;
    
    // Join with tags if filtering by tags
    if (!tagIds.isEmpty()) {
        sql += " INNER JOIN media_tags mt ON m.id = mt.media_id";
    }
    
    // Build WHERE conditions
    if (!searchText.isEmpty()) {
        conditions << "(m.title LIKE :search OR m.path LIKE :search OR m.description LIKE :search)";
    }
    if (!mediaType.isEmpty()) {
        conditions << "m.type = :type";
    }
    if (minRating > 0) {
        conditions << "m.rating >= :rating";
    }
    if (fromDate.isValid()) {
        conditions << "m.created_at >= :fromDate";
    }
    if (toDate.isValid()) {
        conditions << "m.created_at <= :toDate";
    }
    if (!tagIds.isEmpty()) {
        QStringList tagPlaceholders;
        for (int i = 0; i < tagIds.size(); ++i) {
            tagPlaceholders << QString(":tag%1").arg(i);
        }
        conditions << QString("mt.tag_id IN (%1)").arg(tagPlaceholders.join(", "));
    }
    
    if (!conditions.isEmpty()) {
        sql += " WHERE " + conditions.join(" AND ");
    }
    
    sql += " ORDER BY m.created_at DESC";
    
    QSqlQuery query(m_db);
    query.prepare(sql);
    
    // Bind values
    if (!searchText.isEmpty()) {
        query.bindValue(":search", "%" + searchText + "%");
    }
    if (!mediaType.isEmpty()) {
        query.bindValue(":type", mediaType);
    }
    if (minRating > 0) {
        query.bindValue(":rating", minRating);
    }
    if (fromDate.isValid()) {
        query.bindValue(":fromDate", fromDate.toString(Qt::ISODate));
    }
    if (toDate.isValid()) {
        query.bindValue(":toDate", toDate.toString(Qt::ISODate));
    }
    for (int i = 0; i < tagIds.size(); ++i) {
        query.bindValue(QString(":tag%1").arg(i), tagIds[i]);
    }
    
    if (query.exec()) {
        while (query.next()) {
            items.append(mediaItemFromQuery(query));
        }
    }
    
    return items;
}

int Database::getMediaItemCount()
{
    QSqlQuery query(m_db);
    query.exec("SELECT COUNT(*) FROM media_items");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool Database::mediaItemExists(const QString& path)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT 1 FROM media_items WHERE path = :path LIMIT 1");
    query.bindValue(":path", path);
    return query.exec() && query.next();
}

// Tags CRUD

qint64 Database::insertTag(const QString& name)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO tags (name) VALUES (:name)");
    query.bindValue(":name", name);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return -1;
    }
    
    qint64 id = query.lastInsertId().toLongLong();
    emit tagAdded(id);
    return id;
}

bool Database::deleteTag(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM tags WHERE id = :id");
    query.bindValue(":id", id);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    emit tagDeleted(id);
    return true;
}

std::shared_ptr<Tag> Database::getTag(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM tags WHERE id = :id");
    query.bindValue(":id", id);
    
    if (query.exec() && query.next()) {
        auto tag = std::make_shared<Tag>();
        tag->setId(query.value("id").toLongLong());
        tag->setName(query.value("name").toString());
        tag->setColor(query.value("color").toString());
        return tag;
    }
    return nullptr;
}

std::shared_ptr<Tag> Database::getTagByName(const QString& name)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM tags WHERE name = :name");
    query.bindValue(":name", name);
    
    if (query.exec() && query.next()) {
        auto tag = std::make_shared<Tag>();
        tag->setId(query.value("id").toLongLong());
        tag->setName(query.value("name").toString());
        tag->setColor(query.value("color").toString());
        return tag;
    }
    return nullptr;
}

QVector<std::shared_ptr<Tag>> Database::getAllTags()
{
    QVector<std::shared_ptr<Tag>> tags;
    QSqlQuery query(m_db);
    query.exec("SELECT * FROM tags ORDER BY name");
    
    while (query.next()) {
        auto tag = std::make_shared<Tag>();
        tag->setId(query.value("id").toLongLong());
        tag->setName(query.value("name").toString());
        tag->setColor(query.value("color").toString());
        tags.append(tag);
    }
    return tags;
}

// Media-Tag associations

bool Database::addTagToMedia(qint64 mediaId, qint64 tagId)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT OR IGNORE INTO media_tags (media_id, tag_id) VALUES (:mediaId, :tagId)");
    query.bindValue(":mediaId", mediaId);
    query.bindValue(":tagId", tagId);
    return query.exec();
}

bool Database::removeTagFromMedia(qint64 mediaId, qint64 tagId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM media_tags WHERE media_id = :mediaId AND tag_id = :tagId");
    query.bindValue(":mediaId", mediaId);
    query.bindValue(":tagId", tagId);
    return query.exec();
}

QVector<std::shared_ptr<Tag>> Database::getTagsForMedia(qint64 mediaId)
{
    QVector<std::shared_ptr<Tag>> tags;
    QSqlQuery query(m_db);
    query.prepare(R"(
        SELECT t.* FROM tags t
        INNER JOIN media_tags mt ON t.id = mt.tag_id
        WHERE mt.media_id = :mediaId
        ORDER BY t.name
    )");
    query.bindValue(":mediaId", mediaId);
    
    if (query.exec()) {
        while (query.next()) {
            auto tag = std::make_shared<Tag>();
            tag->setId(query.value("id").toLongLong());
            tag->setName(query.value("name").toString());
            tag->setColor(query.value("color").toString());
            tags.append(tag);
        }
    }
    return tags;
}

QVector<std::shared_ptr<MediaItem>> Database::getMediaForTag(qint64 tagId)
{
    QVector<std::shared_ptr<MediaItem>> items;
    QSqlQuery query(m_db);
    query.prepare(R"(
        SELECT m.* FROM media_items m
        INNER JOIN media_tags mt ON m.id = mt.media_id
        WHERE mt.tag_id = :tagId
        ORDER BY m.created_at DESC
    )");
    query.bindValue(":tagId", tagId);
    
    if (query.exec()) {
        while (query.next()) {
            items.append(mediaItemFromQuery(query));
        }
    }
    return items;
}

// Library paths

bool Database::addLibraryPath(const QString& path)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT OR IGNORE INTO library_paths (path) VALUES (:path)");
    query.bindValue(":path", path);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    if (query.numRowsAffected() > 0) {
        emit libraryPathAdded(path);
    }
    return true;
}

bool Database::removeLibraryPath(const QString& path)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM library_paths WHERE path = :path");
    query.bindValue(":path", path);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    if (query.numRowsAffected() > 0) {
        emit libraryPathRemoved(path);
    }
    return true;
}

QStringList Database::getLibraryPaths()
{
    QStringList paths;
    QSqlQuery query(m_db);
    query.exec("SELECT path FROM library_paths ORDER BY added_at");
    
    while (query.next()) {
        paths.append(query.value(0).toString());
    }
    return paths;
}

// Collections CRUD

qint64 Database::insertCollection(std::shared_ptr<Collection> collection)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO collections (name, type, icon, filter_media_type, filter_min_rating, 
                                 filter_from_date, filter_to_date, created_at)
        VALUES (:name, :type, :icon, :filterType, :filterRating, :fromDate, :toDate, :created)
    )");
    
    query.bindValue(":name", collection->name());
    query.bindValue(":type", static_cast<int>(collection->type()));
    query.bindValue(":icon", collection->icon());
    query.bindValue(":filterType", collection->filterMediaType());
    query.bindValue(":filterRating", collection->filterMinRating());
    query.bindValue(":fromDate", collection->filterFromDate().isValid() 
                    ? collection->filterFromDate().toString(Qt::ISODate) : QString());
    query.bindValue(":toDate", collection->filterToDate().isValid() 
                    ? collection->filterToDate().toString(Qt::ISODate) : QString());
    query.bindValue(":created", collection->createdAt().isValid() 
                    ? collection->createdAt().toString(Qt::ISODate) 
                    : QDateTime::currentDateTime().toString(Qt::ISODate));
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return -1;
    }
    
    return query.lastInsertId().toLongLong();
}

bool Database::updateCollection(std::shared_ptr<Collection> collection)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE collections SET name = :name, icon = :icon, 
            filter_media_type = :filterType, filter_min_rating = :filterRating,
            filter_from_date = :fromDate, filter_to_date = :toDate
        WHERE id = :id
    )");
    
    query.bindValue(":id", collection->id());
    query.bindValue(":name", collection->name());
    query.bindValue(":icon", collection->icon());
    query.bindValue(":filterType", collection->filterMediaType());
    query.bindValue(":filterRating", collection->filterMinRating());
    query.bindValue(":fromDate", collection->filterFromDate().isValid() 
                    ? collection->filterFromDate().toString(Qt::ISODate) : QString());
    query.bindValue(":toDate", collection->filterToDate().isValid() 
                    ? collection->filterToDate().toString(Qt::ISODate) : QString());
    
    return query.exec();
}

bool Database::deleteCollection(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM collections WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}

std::shared_ptr<Collection> Database::getCollection(qint64 id)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM collections WHERE id = :id");
    query.bindValue(":id", id);
    
    if (query.exec() && query.next()) {
        auto collection = std::make_shared<Collection>();
        collection->setId(query.value("id").toLongLong());
        collection->setName(query.value("name").toString());
        collection->setType(static_cast<Collection::Type>(query.value("type").toInt()));
        collection->setIcon(query.value("icon").toString());
        collection->setFilterMediaType(query.value("filter_media_type").toString());
        collection->setFilterMinRating(query.value("filter_min_rating").toInt());
        collection->setFilterFromDate(QDateTime::fromString(
            query.value("filter_from_date").toString(), Qt::ISODate));
        collection->setFilterToDate(QDateTime::fromString(
            query.value("filter_to_date").toString(), Qt::ISODate));
        collection->setCreatedAt(QDateTime::fromString(
            query.value("created_at").toString(), Qt::ISODate));
        return collection;
    }
    return nullptr;
}

QVector<std::shared_ptr<Collection>> Database::getAllCollections()
{
    QVector<std::shared_ptr<Collection>> collections;
    QSqlQuery query(m_db);
    query.exec("SELECT * FROM collections ORDER BY created_at");
    
    while (query.next()) {
        auto collection = std::make_shared<Collection>();
        collection->setId(query.value("id").toLongLong());
        collection->setName(query.value("name").toString());
        collection->setType(static_cast<Collection::Type>(query.value("type").toInt()));
        collection->setIcon(query.value("icon").toString());
        collection->setFilterMediaType(query.value("filter_media_type").toString());
        collection->setFilterMinRating(query.value("filter_min_rating").toInt());
        collection->setFilterFromDate(QDateTime::fromString(
            query.value("filter_from_date").toString(), Qt::ISODate));
        collection->setFilterToDate(QDateTime::fromString(
            query.value("filter_to_date").toString(), Qt::ISODate));
        collection->setCreatedAt(QDateTime::fromString(
            query.value("created_at").toString(), Qt::ISODate));
        collections.append(collection);
    }
    return collections;
}

bool Database::addMediaToCollection(qint64 collectionId, qint64 mediaId)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT OR IGNORE INTO collection_media (collection_id, media_id) VALUES (:collId, :mediaId)");
    query.bindValue(":collId", collectionId);
    query.bindValue(":mediaId", mediaId);
    return query.exec();
}

bool Database::removeMediaFromCollection(qint64 collectionId, qint64 mediaId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM collection_media WHERE collection_id = :collId AND media_id = :mediaId");
    query.bindValue(":collId", collectionId);
    query.bindValue(":mediaId", mediaId);
    return query.exec();
}

QVector<std::shared_ptr<MediaItem>> Database::getMediaInCollection(qint64 collectionId)
{
    QVector<std::shared_ptr<MediaItem>> items;
    QSqlQuery query(m_db);
    query.prepare(R"(
        SELECT m.* FROM media_items m
        INNER JOIN collection_media cm ON m.id = cm.media_id
        WHERE cm.collection_id = :collId
        ORDER BY m.created_at DESC
    )");
    query.bindValue(":collId", collectionId);
    
    if (query.exec()) {
        while (query.next()) {
            items.append(mediaItemFromQuery(query));
        }
    }
    return items;
}

// Untagged media

QVector<std::shared_ptr<MediaItem>> Database::getUntaggedMediaItems()
{
    QVector<std::shared_ptr<MediaItem>> items;
    QSqlQuery query(m_db);
    query.exec(R"(
        SELECT m.* FROM media_items m
        LEFT JOIN media_tags mt ON m.id = mt.media_id
        WHERE mt.tag_id IS NULL
        ORDER BY m.created_at DESC
    )");
    
    while (query.next()) {
        items.append(mediaItemFromQuery(query));
    }
    return items;
}

// Transactions

bool Database::beginTransaction()
{
    return m_db.transaction();
}

bool Database::commitTransaction()
{
    return m_db.commit();
}

bool Database::rollbackTransaction()
{
    return m_db.rollback();
}

QString Database::lastError() const
{
    return m_lastError;
}
