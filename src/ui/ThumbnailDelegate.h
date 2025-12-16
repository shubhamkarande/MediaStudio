#ifndef THUMBNAILDELEGATE_H
#define THUMBNAILDELEGATE_H

#include <QStyledItemDelegate>

/**
 * @brief Custom delegate for rendering media thumbnails in grid view
 */
class ThumbnailDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit ThumbnailDelegate(int thumbnailSize = 256, QObject* parent = nullptr);
    
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    
    void setThumbnailSize(int size);
    int thumbnailSize() const { return m_thumbnailSize; }

private:
    void drawThumbnail(QPainter* painter, const QRect& rect,
                       const QPixmap& thumbnail, bool isVideo) const;
    void drawRating(QPainter* painter, const QRect& rect, int rating) const;
    void drawVideoOverlay(QPainter* painter, const QRect& rect,
                          const QString& duration) const;
    
    int m_thumbnailSize;
    int m_labelHeight = 30;
    int m_padding = 4;
};

#endif // THUMBNAILDELEGATE_H
