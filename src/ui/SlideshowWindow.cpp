#include "SlideshowWindow.h"
#include "models/MediaItem.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QKeyEvent>
#include <QPainter>
#include <QImageReader>
#include <QScreen>
#include <QGuiApplication>

SlideshowWindow::SlideshowWindow(QWidget* parent)
    : QWidget(parent, Qt::Window)
{
    setupUI();
}

void SlideshowWindow::setupUI()
{
    setWindowTitle(tr("Slideshow"));
    setAttribute(Qt::WA_DeleteOnClose);
    setStyleSheet("background-color: black;");
    setCursor(Qt::BlankCursor);
    
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    
    m_imageLabel = new QLabel();
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setScaledContents(false);
    layout->addWidget(m_imageLabel, 1);
    
    m_infoLabel = new QLabel();
    m_infoLabel->setStyleSheet("color: white; background: rgba(0,0,0,128); padding: 8px;");
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->hide();
    layout->addWidget(m_infoLabel);
    
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &SlideshowWindow::showNext);
}

void SlideshowWindow::setMediaItems(const QVector<std::shared_ptr<MediaItem>>& items)
{
    // Filter to only images
    m_items.clear();
    for (const auto& item : items) {
        if (item->isImage()) {
            m_items.append(item);
        }
    }
}

void SlideshowWindow::start(int startIndex)
{
    if (m_items.isEmpty()) {
        close();
        return;
    }
    
    m_currentIndex = qBound(0, startIndex, m_items.size() - 1);
    
    // Go fullscreen
    showFullScreen();
    
    // Show first image
    showCurrentImage();
    
    // Start timer
    m_timer->start(m_interval);
    m_paused = false;
}

void SlideshowWindow::stop()
{
    m_timer->stop();
    close();
    emit closed();
}

void SlideshowWindow::showNext()
{
    m_currentIndex++;
    if (m_currentIndex >= m_items.size()) {
        if (m_loop) {
            m_currentIndex = 0;
        } else {
            stop();
            return;
        }
    }
    showCurrentImage();
}

void SlideshowWindow::showPrevious()
{
    m_currentIndex--;
    if (m_currentIndex < 0) {
        if (m_loop) {
            m_currentIndex = m_items.size() - 1;
        } else {
            m_currentIndex = 0;
        }
    }
    showCurrentImage();
}

void SlideshowWindow::togglePause()
{
    m_paused = !m_paused;
    if (m_paused) {
        m_timer->stop();
        m_infoLabel->setText(tr("Paused - Press Space to resume"));
        m_infoLabel->show();
    } else {
        m_timer->start(m_interval);
        m_infoLabel->hide();
    }
}

void SlideshowWindow::showCurrentImage()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_items.size()) return;
    
    auto item = m_items[m_currentIndex];
    
    // Load image
    QImageReader reader(item->path());
    reader.setAutoTransform(true);
    
    // Scale to screen size
    QSize screenSize = QGuiApplication::primaryScreen()->size();
    QSize imageSize = reader.size();
    
    if (imageSize.isValid() && 
        (imageSize.width() > screenSize.width() || imageSize.height() > screenSize.height())) {
        QSize scaledSize = imageSize.scaled(screenSize, Qt::KeepAspectRatio);
        reader.setScaledSize(scaledSize);
    }
    
    QImage image = reader.read();
    if (!image.isNull()) {
        m_currentPixmap = QPixmap::fromImage(image);
        update(); // Trigger repaint
    }
}

void SlideshowWindow::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);
    
    if (!m_currentPixmap.isNull()) {
        // Center the image
        QRect imageRect = m_currentPixmap.rect();
        imageRect.moveCenter(rect().center());
        painter.drawPixmap(imageRect.topLeft(), m_currentPixmap);
    }
}

void SlideshowWindow::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
        case Qt::Key_Escape:
            stop();
            break;
        case Qt::Key_Space:
            togglePause();
            break;
        case Qt::Key_Right:
        case Qt::Key_Down:
        case Qt::Key_PageDown:
            showNext();
            break;
        case Qt::Key_Left:
        case Qt::Key_Up:
        case Qt::Key_PageUp:
            showPrevious();
            break;
        case Qt::Key_Home:
            m_currentIndex = 0;
            showCurrentImage();
            break;
        case Qt::Key_End:
            m_currentIndex = m_items.size() - 1;
            showCurrentImage();
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

void SlideshowWindow::mousePressEvent(QMouseEvent* event)
{
    Q_UNUSED(event)
    showNext();
}

void SlideshowWindow::mouseDoubleClickEvent(QMouseEvent* event)
{
    Q_UNUSED(event)
    stop();
}
