#ifndef PREVIEWPANEL_H
#define PREVIEWPANEL_H

#include <QWidget>
#include <memory>

class MediaItem;
class QLabel;
class QVideoWidget;
class QMediaPlayer;
class QAudioOutput;
class QStackedWidget;
class QPushButton;
class QSlider;

/**
 * @brief Preview panel for images and videos
 */
class PreviewPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PreviewPanel(QWidget* parent = nullptr);
    ~PreviewPanel();
    
public slots:
    void setMediaItem(std::shared_ptr<MediaItem> item);
    void clear();

private slots:
    void onPlayPause();
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onSeek(int position);

private:
    void setupUI();
    void showImage(const QString& path);
    void showVideo(const QString& path);
    
    QStackedWidget* m_stack = nullptr;
    
    // Image viewer
    QLabel* m_imageLabel = nullptr;
    
    // Video player
    QWidget* m_videoContainer = nullptr;
    QVideoWidget* m_videoWidget = nullptr;
    QMediaPlayer* m_player = nullptr;
    QAudioOutput* m_audioOutput = nullptr;
    QPushButton* m_playButton = nullptr;
    QSlider* m_seekSlider = nullptr;
    QLabel* m_timeLabel = nullptr;
    
    std::shared_ptr<MediaItem> m_currentItem;
};

#endif // PREVIEWPANEL_H
