#ifndef COLLECTIONMODEL_H
#define COLLECTIONMODEL_H

#include <QAbstractListModel>
#include <QVector>
#include <memory>

class Collection;

/**
 * @brief Qt model for displaying collections
 */
class CollectionModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,
        IconRole,
        CountRole
    };

    explicit CollectionModel(QObject* parent = nullptr);
    
    // QAbstractListModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    
    // Data management
    void setCollections(const QVector<std::shared_ptr<Collection>>& collections);
    void addCollection(std::shared_ptr<Collection> collection);
    void removeCollection(qint64 id);
    void updateCollection(std::shared_ptr<Collection> collection);
    void clear();
    
    // Access
    std::shared_ptr<Collection> collectionAt(int row) const;
    std::shared_ptr<Collection> collectionById(qint64 id) const;
    
    // Loading
    void loadFromDatabase();
    void loadBuiltInCollections();

private:
    QVector<std::shared_ptr<Collection>> m_collections;
};

#endif // COLLECTIONMODEL_H
