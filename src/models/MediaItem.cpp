#include "MediaItem.h"
#include <QFileInfo>

QString MediaItem::fileName() const
{
    return QFileInfo(m_path).fileName();
}

QString MediaItem::extension() const
{
    return QFileInfo(m_path).suffix().toLower();
}

QString MediaItem::fileSizeFormatted() const
{
    const qint64 kb = 1024;
    const qint64 mb = kb * 1024;
    const qint64 gb = mb * 1024;
    
    if (m_fileSize >= gb) {
        return QString::number(m_fileSize / static_cast<double>(gb), 'f', 2) + " GB";
    } else if (m_fileSize >= mb) {
        return QString::number(m_fileSize / static_cast<double>(mb), 'f', 2) + " MB";
    } else if (m_fileSize >= kb) {
        return QString::number(m_fileSize / static_cast<double>(kb), 'f', 2) + " KB";
    }
    return QString::number(m_fileSize) + " B";
}

QString MediaItem::durationFormatted() const
{
    if (m_duration <= 0) return QString();
    
    int hours = m_duration / 3600;
    int minutes = (m_duration % 3600) / 60;
    int seconds = m_duration % 60;
    
    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
    return QString("%1:%2")
        .arg(minutes)
        .arg(seconds, 2, 10, QChar('0'));
}

QString MediaItem::dimensions() const
{
    if (m_width > 0 && m_height > 0) {
        return QString("%1 × %2").arg(m_width).arg(m_height);
    }
    return QString();
}

bool MediaItem::fileExists() const
{
    return QFileInfo::exists(m_path);
}
