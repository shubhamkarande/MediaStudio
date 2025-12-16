#ifndef TAGMODEL_H
#define TAGMODEL_H

#include <QAbstractListModel>
#include <QVector>
#include <memory>

class Tag;

/**
 * @brief Qt model for displaying tags
 */
class TagModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        ColorRole
    };

    explicit TagModel(QObject* parent = nullptr);
    
    // QAbstractListModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    
    // Data management
    void setTags(const QVector<std::shared_ptr<Tag>>& tags);
    void addTag(std::shared_ptr<Tag> tag);
    void removeTag(qint64 id);
    void clear();
    
    // Access
    std::shared_ptr<Tag> tagAt(int row) const;
    std::shared_ptr<Tag> tagById(qint64 id) const;
    
    // Loading
    void loadFromDatabase();

private:
    QVector<std::shared_ptr<Tag>> m_tags;
};

#endif // TAGMODEL_H
