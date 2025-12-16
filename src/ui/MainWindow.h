#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <memory>

class MediaGrid;
class MediaList;
class PreviewPanel;
class EditorPanel;
class LibraryPanel;
class SearchPanel;
class CollectionPanel;
class MediaScanner;
class MediaItemModel;
class TagModel;
class CollectionModel;
class QLabel;
class QProgressBar;
class QDockWidget;
class QStackedWidget;

/**
 * @brief Main application window with dockable panels
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
    
public slots:
    void addLibraryFolder(const QString& path = QString());
    void removeLibraryFolder();
    void refreshLibrary();
    void showGridView();
    void showListView();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // File menu
    void onAddFolder();
    void onRemoveFolder();
    void onImportFiles();
    void onExportSelected();
    void onQuit();
    
    // Edit menu
    void onSelectAll();
    void onDeselectAll();
    void onDeleteSelected();
    
    // View menu
    void onTogglePreview();
    void onToggleEditor();
    void onToggleLibrary();
    void onToggleSearch();
    void onToggleCollections();
    void onFullscreen();
    void onZoomIn();
    void onZoomOut();
    void onStartSlideshow();
    
    // Tools menu
    void onGenerateThumbnails();
    void onClearThumbnailCache();
    void onFindDuplicates();
    
    // Help menu
    void onAbout();
    void onKeyboardShortcuts();
    
    // Scanner signals
    void onScanStarted();
    void onScanProgress(int current, int total);
    void onScanFinished(int total);
    
    // Selection
    void onSelectionChanged();
    
    // Search/Filter
    void onSearchTextChanged(const QString& text);
    void onFilterChanged();

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupDockWidgets();
    void setupConnections();
    void loadSettings();
    void saveSettings();
    void updateStatusBar();
    void applySearch();
    
    // Central widget
    QStackedWidget* m_viewStack = nullptr;
    MediaGrid* m_gridView = nullptr;
    MediaList* m_listView = nullptr;
    
    // Dock widgets
    QDockWidget* m_previewDock = nullptr;
    QDockWidget* m_editorDock = nullptr;
    QDockWidget* m_libraryDock = nullptr;
    QDockWidget* m_searchDock = nullptr;
    QDockWidget* m_collectionsDock = nullptr;
    
    // Panels
    PreviewPanel* m_previewPanel = nullptr;
    EditorPanel* m_editorPanel = nullptr;
    LibraryPanel* m_libraryPanel = nullptr;
    SearchPanel* m_searchPanel = nullptr;
    CollectionPanel* m_collectionsPanel = nullptr;
    
    // Status bar
    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
    
    // Data
    MediaItemModel* m_mediaModel = nullptr;
    TagModel* m_tagModel = nullptr;
    CollectionModel* m_collectionModel = nullptr;
    MediaScanner* m_scanner = nullptr;
    
    // State
    QString m_currentSearchText;
    QString m_currentTypeFilter;
    int m_currentRatingFilter = 0;
};

#endif // MAINWINDOW_H
