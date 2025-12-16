#ifndef COLLECTION_H
#define COLLECTION_H

#include <QString>
#include <QVector>
#include <QDateTime>

/**
 * @brief Data model for a collection (manual or smart)
 */
class Collection
{
public:
    enum Type {
        Manual,     // User manually adds items
        Smart       // Items auto-populated by filter criteria
    };
    
    Collection() = default;
    
    // Getters
    qint64 id() const { return m_id; }
    QString name() const { return m_name; }
    Type type() const { return m_type; }
    QString icon() const { return m_icon; }
    QDateTime createdAt() const { return m_createdAt; }
    
    // Smart collection filter criteria
    QString filterMediaType() const { return m_filterMediaType; }
    int filterMinRating() const { return m_filterMinRating; }
    QDateTime filterFromDate() const { return m_filterFromDate; }
    QDateTime filterToDate() const { return m_filterToDate; }
    QVector<qint64> filterTagIds() const { return m_filterTagIds; }
    
    // Setters
    void setId(qint64 id) { m_id = id; }
    void setName(const QString& name) { m_name = name; }
    void setType(Type type) { m_type = type; }
    void setIcon(const QString& icon) { m_icon = icon; }
    void setCreatedAt(const QDateTime& dt) { m_createdAt = dt; }
    
    void setFilterMediaType(const QString& type) { m_filterMediaType = type; }
    void setFilterMinRating(int rating) { m_filterMinRating = rating; }
    void setFilterFromDate(const QDateTime& dt) { m_filterFromDate = dt; }
    void setFilterToDate(const QDateTime& dt) { m_filterToDate = dt; }
    void setFilterTagIds(const QVector<qint64>& ids) { m_filterTagIds = ids; }
    
    // Helpers
    bool isManual() const { return m_type == Manual; }
    bool isSmart() const { return m_type == Smart; }

private:
    qint64 m_id = 0;
    QString m_name;
    Type m_type = Manual;
    QString m_icon = "📁";
    QDateTime m_createdAt;
    
    // Smart collection filters
    QString m_filterMediaType;
    int m_filterMinRating = 0;
    QDateTime m_filterFromDate;
    QDateTime m_filterToDate;
    QVector<qint64> m_filterTagIds;
};

#endif // COLLECTION_H
