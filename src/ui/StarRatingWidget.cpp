#include "StarRatingWidget.h"

#include <QPainter>
#include <QMouseEvent>

StarRatingWidget::StarRatingWidget(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumSize(sizeHint());
}

QSize StarRatingWidget::sizeHint() const
{
    int width = m_starSize * 5 + m_spacing * 4;
    return QSize(width, m_starSize);
}

void StarRatingWidget::setRating(int rating)
{
    rating = qBound(0, rating, 5);
    if (m_rating != rating) {
        m_rating = rating;
        update();
        emit ratingChanged(m_rating);
    }
}

void StarRatingWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    int displayRating = m_hoverRating > 0 ? m_hoverRating : m_rating;
    
    QFont font = painter.font();
    font.setPointSize(m_starSize - 4);
    painter.setFont(font);
    
    for (int i = 0; i < 5; ++i) {
        int x = i * (m_starSize + m_spacing);
        QRect starRect(x, 0, m_starSize, m_starSize);
        
        if (i < displayRating) {
            painter.setPen(QColor(255, 200, 50));
            painter.drawText(starRect, Qt::AlignCenter, "★");
        } else {
            painter.setPen(QColor(100, 100, 100));
            painter.drawText(starRect, Qt::AlignCenter, "☆");
        }
    }
}

void StarRatingWidget::mousePressEvent(QMouseEvent* event)
{
    int rating = ratingFromPosition(event->position().toPoint().x());
    setRating(rating);
}

void StarRatingWidget::mouseMoveEvent(QMouseEvent* event)
{
    m_hoverRating = ratingFromPosition(event->position().toPoint().x());
    update();
}

void StarRatingWidget::leaveEvent(QEvent* event)
{
    Q_UNUSED(event)
    m_hoverRating = 0;
    update();
}

int StarRatingWidget::ratingFromPosition(int x) const
{
    int starWidth = m_starSize + m_spacing;
    int rating = (x / starWidth) + 1;
    return qBound(1, rating, 5);
}
