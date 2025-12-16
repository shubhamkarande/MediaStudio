#include "MediaItemModel.h"
#include "MediaItem.h"
#include "core/Database.h"
#include "core/ThumbnailGenerator.h"

MediaItemModel::MediaItemModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int MediaItemModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_items.size();
}

QVariant MediaItemModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return QVariant();
    
    const auto& item = m_items[index.row()];
    
    switch (role) {
        case Qt::DisplayRole:
        case TitleRole:
            return item->title();
        case Qt::DecorationRole:
        case ThumbnailRole: {
            QPixmap thumb = ThumbnailGenerator::instance().getThumbnailCached(item->path());
            if (thumb.isNull()) {
                // Request async generation
                ThumbnailGenerator::instance().generateAsync(item->path());
            }
            return thumb;
        }
        case IdRole:
            return item->id();
        case PathRole:
            return item->path();
        case TypeRole:
            return item->type();
        case DescriptionRole:
            return item->description();
        case RatingRole:
            return item->rating();
        case CreatedAtRole:
            return item->createdAt();
        case FileSizeRole:
            return item->fileSizeFormatted();
        case DimensionsRole:
            return item->dimensions();
        case DurationRole:
            return item->durationFormatted();
        case FileNameRole:
            return item->fileName();
    }
    
    return QVariant();
}

QHash<int, QByteArray> MediaItemModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "id";
    roles[PathRole] = "path";
    roles[TypeRole] = "type";
    roles[TitleRole] = "title";
    roles[DescriptionRole] = "description";
    roles[RatingRole] = "rating";
    roles[CreatedAtRole] = "createdAt";
    roles[ThumbnailRole] = "thumbnail";
    roles[FileSizeRole] = "fileSize";
    roles[DimensionsRole] = "dimensions";
    roles[DurationRole] = "duration";
    roles[FileNameRole] = "fileName";
    return roles;
}

void MediaItemModel::setMediaItems(const QVector<std::shared_ptr<MediaItem>>& items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
    emit itemCountChanged(m_items.size());
}

void MediaItemModel::addMediaItem(std::shared_ptr<MediaItem> item)
{
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append(item);
    endInsertRows();
    emit itemCountChanged(m_items.size());
}

void MediaItemModel::removeMediaItem(qint64 id)
{
    int idx = indexOf(id);
    if (idx >= 0) {
        beginRemoveRows(QModelIndex(), idx, idx);
        m_items.removeAt(idx);
        endRemoveRows();
        emit itemCountChanged(m_items.size());
    }
}

void MediaItemModel::updateMediaItem(std::shared_ptr<MediaItem> item)
{
    int idx = indexOf(item->id());
    if (idx >= 0) {
        m_items[idx] = item;
        QModelIndex modelIndex = index(idx);
        emit dataChanged(modelIndex, modelIndex);
    }
}

void MediaItemModel::clear()
{
    beginResetModel();
    m_items.clear();
    endResetModel();
    emit itemCountChanged(0);
}

std::shared_ptr<MediaItem> MediaItemModel::itemAt(int row) const
{
    if (row >= 0 && row < m_items.size()) {
        return m_items[row];
    }
    return nullptr;
}

std::shared_ptr<MediaItem> MediaItemModel::itemById(qint64 id) const
{
    for (const auto& item : m_items) {
        if (item->id() == id) {
            return item;
        }
    }
    return nullptr;
}

int MediaItemModel::indexOf(qint64 id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i]->id() == id) {
            return i;
        }
    }
    return -1;
}

QVector<std::shared_ptr<MediaItem>> MediaItemModel::selectedItems(
    const QModelIndexList& indexes) const
{
    QVector<std::shared_ptr<MediaItem>> items;
    for (const QModelIndex& idx : indexes) {
        if (auto item = itemAt(idx.row())) {
            items.append(item);
        }
    }
    return items;
}

void MediaItemModel::loadFromDatabase()
{
    setMediaItems(Database::instance().getAllMediaItems());
}

void MediaItemModel::loadWithFilter(const QString& searchText,
                                     const QString& mediaType,
                                     int minRating)
{
    auto items = Database::instance().searchMediaItems(
        searchText, mediaType, minRating
    );
    setMediaItems(items);
}
