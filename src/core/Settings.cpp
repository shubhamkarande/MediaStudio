#include "Settings.h"
#include <QStandardPaths>
#include <QDir>

Settings& Settings::instance()
{
    static Settings instance;
    return instance;
}

Settings::Settings()
    : QObject(nullptr)
    , m_settings("MediaStudio", "MediaStudio")
{
}

// Library paths

QStringList Settings::libraryPaths() const
{
    return m_settings.value("library/paths", QStringList()).toStringList();
}

void Settings::setLibraryPaths(const QStringList& paths)
{
    m_settings.setValue("library/paths", paths);
    emit libraryPathsChanged();
}

void Settings::addLibraryPath(const QString& path)
{
    QStringList paths = libraryPaths();
    if (!paths.contains(path)) {
        paths.append(path);
        setLibraryPaths(paths);
    }
}

void Settings::removeLibraryPath(const QString& path)
{
    QStringList paths = libraryPaths();
    paths.removeAll(path);
    setLibraryPaths(paths);
}

// Appearance

QString Settings::theme() const
{
    return m_settings.value("appearance/theme", "dark").toString();
}

void Settings::setTheme(const QString& theme)
{
    if (this->theme() != theme) {
        m_settings.setValue("appearance/theme", theme);
        emit themeChanged(theme);
    }
}

int Settings::thumbnailSize() const
{
    return m_settings.value("appearance/thumbnailSize", 256).toInt();
}

void Settings::setThumbnailSize(int size)
{
    size = qBound(64, size, 512);
    if (thumbnailSize() != size) {
        m_settings.setValue("appearance/thumbnailSize", size);
        emit thumbnailSizeChanged(size);
    }
}

// View settings

QString Settings::viewMode() const
{
    return m_settings.value("view/mode", "grid").toString();
}

void Settings::setViewMode(const QString& mode)
{
    if (viewMode() != mode) {
        m_settings.setValue("view/mode", mode);
        emit viewModeChanged(mode);
    }
}

int Settings::gridColumns() const
{
    return m_settings.value("view/gridColumns", 4).toInt();
}

void Settings::setGridColumns(int columns)
{
    m_settings.setValue("view/gridColumns", qBound(2, columns, 10));
}

// Window state

QByteArray Settings::windowGeometry() const
{
    return m_settings.value("window/geometry").toByteArray();
}

void Settings::setWindowGeometry(const QByteArray& geometry)
{
    m_settings.setValue("window/geometry", geometry);
}

QByteArray Settings::windowState() const
{
    return m_settings.value("window/state").toByteArray();
}

void Settings::setWindowState(const QByteArray& state)
{
    m_settings.setValue("window/state", state);
}

// Paths

QString Settings::thumbnailCachePath() const
{
    QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) 
                         + "/thumbnails";
    QString path = m_settings.value("paths/thumbnailCache", defaultPath).toString();
    QDir().mkpath(path);
    return path;
}

void Settings::setThumbnailCachePath(const QString& path)
{
    m_settings.setValue("paths/thumbnailCache", path);
}

QString Settings::exifToolPath() const
{
    return m_settings.value("paths/exiftool", "exiftool").toString();
}

void Settings::setExifToolPath(const QString& path)
{
    m_settings.setValue("paths/exiftool", path);
}

QString Settings::ffmpegPath() const
{
    return m_settings.value("paths/ffmpeg", "ffmpeg").toString();
}

void Settings::setFfmpegPath(const QString& path)
{
    m_settings.setValue("paths/ffmpeg", path);
}

// Metadata

bool Settings::writeMetadataToSidecar() const
{
    return m_settings.value("metadata/sidecar", true).toBool();
}

void Settings::setWriteMetadataToSidecar(bool sidecar)
{
    m_settings.setValue("metadata/sidecar", sidecar);
}

void Settings::sync()
{
    m_settings.sync();
}
