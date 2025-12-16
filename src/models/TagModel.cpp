#include "TagModel.h"
#include "Tag.h"
#include "core/Database.h"

TagModel::TagModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int TagModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_tags.size();
}

QVariant TagModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_tags.size())
        return QVariant();
    
    const auto& tag = m_tags[index.row()];
    
    switch (role) {
        case Qt::DisplayRole:
        case NameRole:
            return tag->name();
        case Qt::DecorationRole:
        case ColorRole:
            return tag->qcolor();
        case IdRole:
            return tag->id();
    }
    
    return QVariant();
}

QHash<int, QByteArray> TagModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "id";
    roles[NameRole] = "name";
    roles[ColorRole] = "color";
    return roles;
}

void TagModel::setTags(const QVector<std::shared_ptr<Tag>>& tags)
{
    beginResetModel();
    m_tags = tags;
    endResetModel();
}

void TagModel::addTag(std::shared_ptr<Tag> tag)
{
    beginInsertRows(QModelIndex(), m_tags.size(), m_tags.size());
    m_tags.append(tag);
    endInsertRows();
}

void TagModel::removeTag(qint64 id)
{
    for (int i = 0; i < m_tags.size(); ++i) {
        if (m_tags[i]->id() == id) {
            beginRemoveRows(QModelIndex(), i, i);
            m_tags.removeAt(i);
            endRemoveRows();
            return;
        }
    }
}

void TagModel::clear()
{
    beginResetModel();
    m_tags.clear();
    endResetModel();
}

std::shared_ptr<Tag> TagModel::tagAt(int row) const
{
    if (row >= 0 && row < m_tags.size()) {
        return m_tags[row];
    }
    return nullptr;
}

std::shared_ptr<Tag> TagModel::tagById(qint64 id) const
{
    for (const auto& tag : m_tags) {
        if (tag->id() == id) {
            return tag;
        }
    }
    return nullptr;
}

void TagModel::loadFromDatabase()
{
    setTags(Database::instance().getAllTags());
}
