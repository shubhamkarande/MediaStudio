#ifndef MEDIASCANNER_H
#define MEDIASCANNER_H

#include <QObject>
#include <QThread>
#include <QStringList>
#include <QSet>
#include <QMutex>
#include <atomic>

/**
 * @brief Background media scanner that discovers and indexes media files
 * 
 * Scans folders recursively for supported media files and emits signals
 * for progress tracking and file discovery.
 */
class MediaScanner : public QObject
{
    Q_OBJECT

public:
    explicit MediaScanner(QObject* parent = nullptr);
    ~MediaScanner();
    
    // Supported formats
    static QStringList supportedImageFormats();
    static QStringList supportedVideoFormats();
    static QStringList supportedFormats();
    static bool isSupported(const QString& filePath);
    static bool isImage(const QString& filePath);
    static bool isVideo(const QString& filePath);
    static QString mediaType(const QString& filePath);
    
    // Scanning
    bool isScanning() const { return m_scanning.load(); }
    int scannedCount() const { return m_scannedCount.load(); }
    int totalCount() const { return m_totalCount.load(); }

public slots:
    void scanFolder(const QString& path);
    void scanFolders(const QStringList& paths);
    void cancel();

signals:
    void started();
    void progress(int current, int total);
    void fileFound(const QString& path, const QString& type);
    void finished(int totalFiles);
    void error(const QString& message);
    void cancelled();

private:
    void scanDirectory(const QString& path, QStringList& foundFiles);
    void processBatch(const QStringList& files);
    
    std::atomic<bool> m_scanning{false};
    std::atomic<bool> m_cancelRequested{false};
    std::atomic<int> m_scannedCount{0};
    std::atomic<int> m_totalCount{0};
    
    QThread* m_thread = nullptr;
    QMutex m_mutex;
    QSet<QString> m_scannedPaths;
};

#endif // MEDIASCANNER_H
