#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QSettings>
#include <QStringList>

/**
 * @brief Singleton application settings manager
 */
class Settings : public QObject
{
    Q_OBJECT

public:
    static Settings& instance();
    
    // Library paths
    QStringList libraryPaths() const;
    void setLibraryPaths(const QStringList& paths);
    void addLibraryPath(const QString& path);
    void removeLibraryPath(const QString& path);
    
    // Appearance
    QString theme() const;
    void setTheme(const QString& theme);
    int thumbnailSize() const;
    void setThumbnailSize(int size);
    
    // View settings
    QString viewMode() const; // "grid" or "list"
    void setViewMode(const QString& mode);
    int gridColumns() const;
    void setGridColumns(int columns);
    
    // Window state
    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray& geometry);
    QByteArray windowState() const;
    void setWindowState(const QByteArray& state);
    
    // Paths
    QString thumbnailCachePath() const;
    void setThumbnailCachePath(const QString& path);
    QString exifToolPath() const;
    void setExifToolPath(const QString& path);
    QString ffmpegPath() const;
    void setFfmpegPath(const QString& path);
    
    // Metadata
    bool writeMetadataToSidecar() const;
    void setWriteMetadataToSidecar(bool sidecar);
    
    // Sync
    void sync();

signals:
    void themeChanged(const QString& theme);
    void thumbnailSizeChanged(int size);
    void viewModeChanged(const QString& mode);
    void libraryPathsChanged();

private:
    Settings();
    ~Settings() = default;
    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;
    
    QSettings m_settings;
};

#endif // SETTINGS_H
