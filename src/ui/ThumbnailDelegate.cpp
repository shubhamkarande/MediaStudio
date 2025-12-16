#include "ThumbnailDelegate.h"
#include "models/MediaItemModel.h"

#include <QPainter>
#include <QPainterPath>
#include <QApplication>

ThumbnailDelegate::ThumbnailDelegate(int thumbnailSize, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_thumbnailSize(thumbnailSize)
{
}

void ThumbnailDelegate::setThumbnailSize(int size)
{
    m_thumbnailSize = qBound(64, size, 512);
}

QSize ThumbnailDelegate::sizeHint(const QStyleOptionViewItem& option,
                                   const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    return QSize(m_thumbnailSize + m_padding * 2,
                 m_thumbnailSize + m_labelHeight + m_padding * 2);
}

void ThumbnailDelegate::paint(QPainter* painter,
                               const QStyleOptionViewItem& option,
                               const QModelIndex& index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    
    QRect rect = option.rect;
    
    // Draw selection/hover background
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(rect, option.palette.highlight());
    } else if (option.state & QStyle::State_MouseOver) {
        QColor hover = option.palette.highlight().color();
        hover.setAlpha(50);
        painter->fillRect(rect, hover);
    }
    
    // Thumbnail rect (centered)
    QRect thumbRect = rect.adjusted(m_padding, m_padding,
                                    -m_padding, -m_labelHeight - m_padding);
    
    // Get thumbnail
    QPixmap thumbnail = index.data(MediaItemModel::ThumbnailRole).value<QPixmap>();
    QString type = index.data(MediaItemModel::TypeRole).toString();
    bool isVideo = (type == "video");
    
    // Draw thumbnail or placeholder
    drawThumbnail(painter, thumbRect, thumbnail, isVideo);
    
    // Draw video duration overlay
    if (isVideo) {
        QString duration = index.data(MediaItemModel::DurationRole).toString();
        drawVideoOverlay(painter, thumbRect, duration);
    }
    
    // Draw rating stars
    int rating = index.data(MediaItemModel::RatingRole).toInt();
    if (rating > 0) {
        QRect ratingRect(rect.left() + m_padding,
                         thumbRect.bottom() - 20,
                         m_thumbnailSize - m_padding * 2, 20);
        drawRating(painter, ratingRect, rating);
    }
    
    // Draw title
    QRect labelRect(rect.left() + m_padding,
                    thumbRect.bottom() + 2,
                    rect.width() - m_padding * 2,
                    m_labelHeight - 4);
    
    QString title = index.data(MediaItemModel::TitleRole).toString();
    if (title.isEmpty()) {
        title = index.data(MediaItemModel::FileNameRole).toString();
    }
    
    QColor textColor = (option.state & QStyle::State_Selected)
                           ? option.palette.highlightedText().color()
                           : option.palette.text().color();
    painter->setPen(textColor);
    
    QFont font = painter->font();
    font.setPointSize(9);
    painter->setFont(font);
    
    QString elidedTitle = painter->fontMetrics().elidedText(
        title, Qt::ElideMiddle, labelRect.width());
    painter->drawText(labelRect, Qt::AlignCenter, elidedTitle);
    
    painter->restore();
}

void ThumbnailDelegate::drawThumbnail(QPainter* painter, const QRect& rect,
                                       const QPixmap& thumbnail, bool isVideo) const
{
    if (thumbnail.isNull()) {
        // Draw placeholder
        QColor bgColor = isVideo ? QColor(60, 60, 80) : QColor(60, 60, 60);
        painter->fillRect(rect, bgColor);
        
        painter->setPen(QColor(100, 100, 100));
        QFont font = painter->font();
        font.setPointSize(32);
        painter->setFont(font);
        painter->drawText(rect, Qt::AlignCenter, isVideo ? "🎬" : "🖼");
    } else {
        // Draw rounded corner background
        painter->setBrush(QColor(30, 30, 30));
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 6, 6);
        
        // Scale and center thumbnail
        QPixmap scaled = thumbnail.scaled(rect.size(),
                                          Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation);
        QRect thumbRect = scaled.rect();
        thumbRect.moveCenter(rect.center());
        
        // Draw with rounded corners
        painter->save();
        QPainterPath clipPath;
        clipPath.addRoundedRect(rect, 6, 6);
        painter->setClipPath(clipPath);
        painter->drawPixmap(thumbRect, scaled);
        painter->restore();
    }
}

void ThumbnailDelegate::drawRating(QPainter* painter, const QRect& rect,
                                    int rating) const
{
    if (rating <= 0) return;
    
    painter->save();
    
    // Semi-transparent background
    QColor bgColor(0, 0, 0, 150);
    painter->fillRect(rect, bgColor);
    
    // Draw stars
    QString stars;
    for (int i = 0; i < 5; ++i) {
        stars += (i < rating) ? "★" : "☆";
    }
    
    painter->setPen(QColor(255, 200, 50));
    QFont font = painter->font();
    font.setPointSize(10);
    painter->setFont(font);
    painter->drawText(rect, Qt::AlignCenter, stars);
    
    painter->restore();
}

void ThumbnailDelegate::drawVideoOverlay(QPainter* painter, const QRect& rect,
                                          const QString& duration) const
{
    painter->save();
    
    // Play icon in center
    QRect playRect(0, 0, 40, 40);
    playRect.moveCenter(rect.center());
    
    painter->setBrush(QColor(0, 0, 0, 128));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(playRect);
    
    // Play triangle
    QPainterPath triangle;
    triangle.moveTo(playRect.center().x() - 8, playRect.center().y() - 12);
    triangle.lineTo(playRect.center().x() + 12, playRect.center().y());
    triangle.lineTo(playRect.center().x() - 8, playRect.center().y() + 12);
    triangle.closeSubpath();
    
    painter->setBrush(Qt::white);
    painter->drawPath(triangle);
    
    // Duration at bottom right
    if (!duration.isEmpty()) {
        QRect durationRect(rect.right() - 60, rect.bottom() - 22, 55, 18);
        painter->fillRect(durationRect, QColor(0, 0, 0, 180));
        
        painter->setPen(Qt::white);
        QFont font = painter->font();
        font.setPointSize(9);
        font.setBold(true);
        painter->setFont(font);
        painter->drawText(durationRect, Qt::AlignCenter, duration);
    }
    
    painter->restore();
}
