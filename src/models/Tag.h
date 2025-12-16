#ifndef TAG_H
#define TAG_H

#include <QString>
#include <QColor>

/**
 * @brief Data model for a tag
 */
class Tag
{
public:
    Tag() = default;
    Tag(const QString& name, const QString& color = "#808080")
        : m_name(name), m_color(color) {}
    
    // Getters
    qint64 id() const { return m_id; }
    QString name() const { return m_name; }
    QString color() const { return m_color; }
    QColor qcolor() const { return QColor(m_color); }
    
    // Setters
    void setId(qint64 id) { m_id = id; }
    void setName(const QString& name) { m_name = name; }
    void setColor(const QString& color) { m_color = color; }

private:
    qint64 m_id = 0;
    QString m_name;
    QString m_color = "#808080";
};

#endif // TAG_H
