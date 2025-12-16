#ifndef STARRATINGWIDGET_H
#define STARRATINGWIDGET_H

#include <QWidget>

/**
 * @brief Interactive star rating widget (1-5 stars)
 */
class StarRatingWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StarRatingWidget(QWidget* parent = nullptr);
    
    int rating() const { return m_rating; }
    void setRating(int rating);
    
    QSize sizeHint() const override;

signals:
    void ratingChanged(int rating);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int ratingFromPosition(int x) const;
    
    int m_rating = 0;
    int m_hoverRating = 0;
    int m_starSize = 20;
    int m_spacing = 4;
};

#endif // STARRATINGWIDGET_H
