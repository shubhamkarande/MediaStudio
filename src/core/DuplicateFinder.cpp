#include "DuplicateFinder.h"
#include "Database.h"
#include "utils/FileUtils.h"
#include "models/MediaItem.h"

#include <QtConcurrent>
#include <QDebug>

DuplicateFinder::DuplicateFinder(QObject* parent)
    : QObject(parent)
{
}

void DuplicateFinder::findDuplicates()
{
    if (m_scanning) return;
    
    m_scanning = true;
    m_cancelRequested = false;
    m_duplicateGroups.clear();
    
    emit started();
    
    QtConcurrent::run([this]() {
        // Get all media items
        auto allItems = Database::instance().getAllMediaItems();
        int total = allItems.size();
        int current = 0;
        
        // Group by hash
        QMap<QString, QVector<std::shared_ptr<MediaItem>>> hashGroups;
        
        for (auto& item : allItems) {
            if (m_cancelRequested) {
                m_scanning = false;
                emit cancelled();
                return;
            }
            
            // Get or calculate hash
            QString hash = item->hash();
            if (hash.isEmpty()) {
                hash = calculateHash(item->path());
                if (!hash.isEmpty()) {
                    item->setHash(hash);
                    // Update in database would be nice, but not critical
                }
            }
            
            if (!hash.isEmpty()) {
                hashGroups[hash].append(item);
            }
            
            current++;
            if (current % 50 == 0) {
                emit progress(current, total);
            }
        }
        
        // Find groups with duplicates
        for (auto it = hashGroups.begin(); it != hashGroups.end(); ++it) {
            if (it.value().size() > 1) {
                DuplicateGroup group;
                group.hash = it.key();
                group.items = it.value();
                
                for (const auto& item : group.items) {
                    group.totalSize += item->fileSize();
                }
                
                m_duplicateGroups.append(group);
            }
        }
        
        m_scanning = false;
        emit finished(m_duplicateGroups.size(), duplicateTotalSize());
    });
}

void DuplicateFinder::findDuplicatesInFolder(const QString& folderPath)
{
    Q_UNUSED(folderPath)
    // TODO: Implement folder-specific duplicate search
    findDuplicates();
}

int DuplicateFinder::duplicateCount() const
{
    int count = 0;
    for (const auto& group : m_duplicateGroups) {
        count += group.items.size() - 1; // Exclude original
    }
    return count;
}

qint64 DuplicateFinder::duplicateTotalSize() const
{
    qint64 size = 0;
    for (const auto& group : m_duplicateGroups) {
        // Size of all duplicates except one (the "original")
        if (group.items.size() > 1) {
            qint64 itemSize = group.items.first()->fileSize();
            size += itemSize * (group.items.size() - 1);
        }
    }
    return size;
}

void DuplicateFinder::cancelScan()
{
    m_cancelRequested = true;
}

QString DuplicateFinder::calculateHash(const QString& filePath)
{
    return FileUtils::calculateFileHash(filePath);
}
