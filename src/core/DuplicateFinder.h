#ifndef DUPLICATEFINDER_H
#define DUPLICATEFINDER_H

#include <QObject>
#include <QVector>
#include <QMap>
#include <memory>

class MediaItem;

/**
 * @brief Service for finding duplicate media files using content hash
 */
class DuplicateFinder : public QObject
{
    Q_OBJECT

public:
    struct DuplicateGroup {
        QVector<std::shared_ptr<MediaItem>> items;
        QString hash;
        qint64 totalSize = 0;
    };
    
    explicit DuplicateFinder(QObject* parent = nullptr);
    
    // Find duplicates
    void findDuplicates();
    void findDuplicatesInFolder(const QString& folderPath);
    
    // Results
    QVector<DuplicateGroup> duplicateGroups() const { return m_duplicateGroups; }
    int duplicateCount() const;
    qint64 duplicateTotalSize() const;
    
    // Actions
    void cancelScan();
    bool isScanning() const { return m_scanning; }

signals:
    void started();
    void progress(int current, int total);
    void finished(int groupCount, qint64 totalSize);
    void cancelled();
    void error(const QString& message);

private:
    QString calculateHash(const QString& filePath);
    
    QVector<DuplicateGroup> m_duplicateGroups;
    bool m_scanning = false;
    bool m_cancelRequested = false;
};

#endif // DUPLICATEFINDER_H
