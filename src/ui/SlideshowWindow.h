#ifndef SLIDESHOWWINDOW_H
#define SLIDESHOWWINDOW_H

#include <QWidget>
#include <QVector>
#include <memory>

class MediaItem;
class QLabel;
class QTimer;
class QPropertyAnimation;

/**
 * @brief Fullscreen slideshow viewer
 */
class SlideshowWindow : public QWidget
{
    Q_OBJECT

public:
    explicit SlideshowWindow(QWidget* parent = nullptr);
    
    void setMediaItems(const QVector<std::shared_ptr<MediaItem>>& items);
    void start(int startIndex = 0);
    void stop();
    
    // Settings
    void setInterval(int msec) { m_interval = msec; }
    int interval() const { return m_interval; }
    void setLoop(bool loop) { m_loop = loop; }
    bool loop() const { return m_loop; }

signals:
    void closed();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private slots:
    void showNext();
    void showPrevious();
    void togglePause();

private:
    void setupUI();
    void showCurrentImage();
    void updateControls();
    
    QVector<std::shared_ptr<MediaItem>> m_items;
    int m_currentIndex = 0;
    int m_interval = 5000; // 5 seconds
    bool m_loop = true;
    bool m_paused = false;
    
    QLabel* m_imageLabel = nullptr;
    QLabel* m_infoLabel = nullptr;
    QTimer* m_timer = nullptr;
    QPixmap m_currentPixmap;
};

#endif // SLIDESHOWWINDOW_H
