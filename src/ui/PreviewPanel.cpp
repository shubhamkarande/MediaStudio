#include "PreviewPanel.h"
#include "models/MediaItem.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QPushButton>
#include <QSlider>
#include <QVideoWidget>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPixmap>
#include <QImageReader>

PreviewPanel::PreviewPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

PreviewPanel::~PreviewPanel()
{
    if (m_player) {
        m_player->stop();
    }
}

void PreviewPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    m_stack = new QStackedWidget(this);
    
    // Image viewer
    m_imageLabel = new QLabel();
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumSize(200, 200);
    m_imageLabel->setStyleSheet("background-color: #1e1e1e;");
    m_imageLabel->setScaledContents(false);
    m_stack->addWidget(m_imageLabel);
    
    // Video container
    m_videoContainer = new QWidget();
    QVBoxLayout* videoLayout = new QVBoxLayout(m_videoContainer);
    videoLayout->setContentsMargins(0, 0, 0, 0);
    videoLayout->setSpacing(4);
    
    // Video widget
    m_videoWidget = new QVideoWidget();
    m_videoWidget->setMinimumSize(200, 150);
    videoLayout->addWidget(m_videoWidget, 1);
    
    // Video controls
    QWidget* controls = new QWidget();
    QHBoxLayout* controlsLayout = new QHBoxLayout(controls);
    controlsLayout->setContentsMargins(4, 0, 4, 4);
    
    m_playButton = new QPushButton("▶");
    m_playButton->setFixedSize(32, 32);
    connect(m_playButton, &QPushButton::clicked, this, &PreviewPanel::onPlayPause);
    controlsLayout->addWidget(m_playButton);
    
    m_seekSlider = new QSlider(Qt::Horizontal);
    m_seekSlider->setRange(0, 0);
    connect(m_seekSlider, &QSlider::sliderMoved, this, &PreviewPanel::onSeek);
    controlsLayout->addWidget(m_seekSlider, 1);
    
    m_timeLabel = new QLabel("0:00 / 0:00");
    m_timeLabel->setMinimumWidth(80);
    controlsLayout->addWidget(m_timeLabel);
    
    videoLayout->addWidget(controls);
    
    m_stack->addWidget(m_videoContainer);
    
    layout->addWidget(m_stack);
    
    // Setup player
    m_player = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);
    m_player->setVideoOutput(m_videoWidget);
    
    connect(m_player, &QMediaPlayer::positionChanged, this, &PreviewPanel::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &PreviewPanel::onDurationChanged);
    
    // Default state
    m_imageLabel->setText(tr("No media selected"));
}

void PreviewPanel::setMediaItem(std::shared_ptr<MediaItem> item)
{
    if (!item) {
        clear();
        return;
    }
    
    m_currentItem = item;
    
    if (item->isImage()) {
        showImage(item->path());
    } else if (item->isVideo()) {
        showVideo(item->path());
    }
}

void PreviewPanel::clear()
{
    m_currentItem = nullptr;
    m_player->stop();
    m_imageLabel->clear();
    m_imageLabel->setText(tr("No media selected"));
    m_stack->setCurrentWidget(m_imageLabel);
}

void PreviewPanel::showImage(const QString& path)
{
    m_player->stop();
    m_stack->setCurrentWidget(m_imageLabel);
    
    QImageReader reader(path);
    reader.setAutoTransform(true);
    
    QSize labelSize = m_imageLabel->size();
    QSize imageSize = reader.size();
    
    if (imageSize.isValid() && (imageSize.width() > labelSize.width() || 
                                 imageSize.height() > labelSize.height())) {
        QSize scaledSize = imageSize.scaled(labelSize, Qt::KeepAspectRatio);
        reader.setScaledSize(scaledSize);
    }
    
    QImage image = reader.read();
    if (!image.isNull()) {
        m_imageLabel->setPixmap(QPixmap::fromImage(image));
    } else {
        m_imageLabel->setText(tr("Failed to load image"));
    }
}

void PreviewPanel::showVideo(const QString& path)
{
    m_stack->setCurrentWidget(m_videoContainer);
    
    m_player->setSource(QUrl::fromLocalFile(path));
    m_playButton->setText("▶");
}

void PreviewPanel::onPlayPause()
{
    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
        m_player->pause();
        m_playButton->setText("▶");
    } else {
        m_player->play();
        m_playButton->setText("⏸");
    }
}

void PreviewPanel::onPositionChanged(qint64 position)
{
    m_seekSlider->setValue(static_cast<int>(position / 1000));
    
    qint64 duration = m_player->duration();
    QString timeStr = QString("%1:%2 / %3:%4")
        .arg(position / 60000)
        .arg((position / 1000) % 60, 2, 10, QChar('0'))
        .arg(duration / 60000)
        .arg((duration / 1000) % 60, 2, 10, QChar('0'));
    m_timeLabel->setText(timeStr);
}

void PreviewPanel::onDurationChanged(qint64 duration)
{
    m_seekSlider->setRange(0, static_cast<int>(duration / 1000));
}

void PreviewPanel::onSeek(int position)
{
    m_player->setPosition(position * 1000);
}
