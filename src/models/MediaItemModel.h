#ifndef MEDIAITEMMODEL_H
#define MEDIAITEMMODEL_H

#include <QAbstractListModel>
#include <QVector>
#include <memory>

class MediaItem;

/**
 * @brief Qt model for displaying media items in views
 */
class MediaItemModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        PathRole,
        TypeRole,
        TitleRole,
        DescriptionRole,
        RatingRole,
        CreatedAtRole,
        ThumbnailRole,
        FileSizeRole,
        DimensionsRole,
        DurationRole,
        FileNameRole
    };

    explicit MediaItemModel(QObject* parent = nullptr);
    
    // QAbstractListModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    
    // Data management
    void setMediaItems(const QVector<std::shared_ptr<MediaItem>>& items);
    void addMediaItem(std::shared_ptr<MediaItem> item);
    void removeMediaItem(qint64 id);
    void updateMediaItem(std::shared_ptr<MediaItem> item);
    void clear();
    
    // Access
    std::shared_ptr<MediaItem> itemAt(int row) const;
    std::shared_ptr<MediaItem> itemById(qint64 id) const;
    int indexOf(qint64 id) const;
    QVector<std::shared_ptr<MediaItem>> selectedItems(const QModelIndexList& indexes) const;
    QVector<std::shared_ptr<MediaItem>> allItems() const { return m_items; }
    
    // Loading
    void loadFromDatabase();
    void loadWithFilter(const QString& searchText = QString(),
                        const QString& mediaType = QString(),
                        int minRating = 0);

signals:
    void itemCountChanged(int count);

private:
    QVector<std::shared_ptr<MediaItem>> m_items;
};

#endif // MEDIAITEMMODEL_H
