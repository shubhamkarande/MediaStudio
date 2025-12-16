#include "CollectionModel.h"
#include "Collection.h"
#include "core/Database.h"

CollectionModel::CollectionModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int CollectionModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_collections.size();
}

QVariant CollectionModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_collections.size())
        return QVariant();
    
    const auto& collection = m_collections[index.row()];
    
    switch (role) {
        case Qt::DisplayRole:
        case NameRole:
            return collection->name();
        case Qt::DecorationRole:
        case IconRole:
            return collection->icon();
        case IdRole:
            return collection->id();
        case TypeRole:
            return static_cast<int>(collection->type());
        case CountRole: {
            // Get item count for this collection
            if (collection->isSmart()) {
                auto items = Database::instance().searchMediaItems(
                    QString(),
                    collection->filterMediaType(),
                    collection->filterMinRating(),
                    collection->filterFromDate(),
                    collection->filterToDate(),
                    collection->filterTagIds()
                );
                return items.size();
            }
            return 0; // TODO: Count for manual collections
        }
    }
    
    return QVariant();
}

QHash<int, QByteArray> CollectionModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "id";
    roles[NameRole] = "name";
    roles[TypeRole] = "type";
    roles[IconRole] = "icon";
    roles[CountRole] = "count";
    return roles;
}

void CollectionModel::setCollections(const QVector<std::shared_ptr<Collection>>& collections)
{
    beginResetModel();
    m_collections = collections;
    endResetModel();
}

void CollectionModel::addCollection(std::shared_ptr<Collection> collection)
{
    beginInsertRows(QModelIndex(), m_collections.size(), m_collections.size());
    m_collections.append(collection);
    endInsertRows();
}

void CollectionModel::removeCollection(qint64 id)
{
    for (int i = 0; i < m_collections.size(); ++i) {
        if (m_collections[i]->id() == id) {
            beginRemoveRows(QModelIndex(), i, i);
            m_collections.removeAt(i);
            endRemoveRows();
            return;
        }
    }
}

void CollectionModel::updateCollection(std::shared_ptr<Collection> collection)
{
    for (int i = 0; i < m_collections.size(); ++i) {
        if (m_collections[i]->id() == collection->id()) {
            m_collections[i] = collection;
            QModelIndex idx = index(i);
            emit dataChanged(idx, idx);
            return;
        }
    }
}

void CollectionModel::clear()
{
    beginResetModel();
    m_collections.clear();
    endResetModel();
}

std::shared_ptr<Collection> CollectionModel::collectionAt(int row) const
{
    if (row >= 0 && row < m_collections.size()) {
        return m_collections[row];
    }
    return nullptr;
}

std::shared_ptr<Collection> CollectionModel::collectionById(qint64 id) const
{
    for (const auto& collection : m_collections) {
        if (collection->id() == id) {
            return collection;
        }
    }
    return nullptr;
}

void CollectionModel::loadFromDatabase()
{
    // Load from database and add built-in
    loadBuiltInCollections();
    
    auto dbCollections = Database::instance().getAllCollections();
    for (const auto& collection : dbCollections) {
        addCollection(collection);
    }
}

void CollectionModel::loadBuiltInCollections()
{
    clear();
    
    // All Media
    auto allMedia = std::make_shared<Collection>();
    allMedia->setId(-1);
    allMedia->setName("All Media");
    allMedia->setType(Collection::Smart);
    allMedia->setIcon("📷");
    addCollection(allMedia);
    
    // All Photos
    auto allPhotos = std::make_shared<Collection>();
    allPhotos->setId(-2);
    allPhotos->setName("All Photos");
    allPhotos->setType(Collection::Smart);
    allPhotos->setIcon("🖼");
    allPhotos->setFilterMediaType("image");
    addCollection(allPhotos);
    
    // All Videos
    auto allVideos = std::make_shared<Collection>();
    allVideos->setId(-3);
    allVideos->setName("All Videos");
    allVideos->setType(Collection::Smart);
    allVideos->setIcon("🎬");
    allVideos->setFilterMediaType("video");
    addCollection(allVideos);
    
    // 5-Star Rated
    auto fiveStars = std::make_shared<Collection>();
    fiveStars->setId(-4);
    fiveStars->setName("5-Star Rated");
    fiveStars->setType(Collection::Smart);
    fiveStars->setIcon("⭐");
    fiveStars->setFilterMinRating(5);
    addCollection(fiveStars);
    
    // Recent (last 30 days)
    auto recent = std::make_shared<Collection>();
    recent->setId(-5);
    recent->setName("Recent");
    recent->setType(Collection::Smart);
    recent->setIcon("🕐");
    recent->setFilterFromDate(QDateTime::currentDateTime().addDays(-30));
    addCollection(recent);
    
    // Untagged
    auto untagged = std::make_shared<Collection>();
    untagged->setId(-6);
    untagged->setName("Untagged");
    untagged->setType(Collection::Smart);
    untagged->setIcon("📌");
    // Note: Untagged filter handled specially in Database
    addCollection(untagged);
}
