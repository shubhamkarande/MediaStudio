#include "MainWindow.h"
#include "MediaGrid.h"
#include "MediaList.h"
#include "PreviewPanel.h"
#include "EditorPanel.h"
#include "LibraryPanel.h"
#include "SearchPanel.h"
#include "CollectionPanel.h"
#include "SlideshowWindow.h"
#include "DuplicatesDialog.h"

#include "core/Database.h"
#include "core/MediaScanner.h"
#include "core/ThumbnailGenerator.h"
#include "core/Settings.h"
#include "models/MediaItemModel.h"
#include "models/TagModel.h"
#include "models/CollectionModel.h"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QProgressBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QShortcut>
#include <QApplication>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("MediaStudio");
    setMinimumSize(1024, 768);
    
    // Create models
    m_mediaModel = new MediaItemModel(this);
    m_tagModel = new TagModel(this);
    m_collectionModel = new CollectionModel(this);
    m_scanner = new MediaScanner(this);
    
    setupUI();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupDockWidgets();
    setupConnections();
    loadSettings();
    
    // Load initial data
    m_mediaModel->loadFromDatabase();
    m_tagModel->loadFromDatabase();
    m_collectionModel->loadFromDatabase();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    // Central widget with stacked views
    m_viewStack = new QStackedWidget(this);
    
    m_gridView = new MediaGrid(this);
    m_gridView->setModel(m_mediaModel);
    
    m_listView = new MediaList(this);
    m_listView->setModel(m_mediaModel);
    
    m_viewStack->addWidget(m_gridView);
    m_viewStack->addWidget(m_listView);
    
    setCentralWidget(m_viewStack);
    
    // Default to grid view
    showGridView();
}

void MainWindow::setupMenuBar()
{
    QMenuBar* menuBar = this->menuBar();
    
    // File menu
    QMenu* fileMenu = menuBar->addMenu(tr("&File"));
    
    QAction* addFolderAction = fileMenu->addAction(tr("Add &Folder..."));
    addFolderAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(addFolderAction, &QAction::triggered, this, &MainWindow::onAddFolder);
    
    QAction* removeFolderAction = fileMenu->addAction(tr("&Remove Folder"));
    connect(removeFolderAction, &QAction::triggered, this, &MainWindow::onRemoveFolder);
    
    fileMenu->addSeparator();
    
    QAction* importAction = fileMenu->addAction(tr("&Import Files..."));
    importAction->setShortcut(QKeySequence("Ctrl+I"));
    connect(importAction, &QAction::triggered, this, &MainWindow::onImportFiles);
    
    QAction* exportAction = fileMenu->addAction(tr("&Export Selected..."));
    exportAction->setShortcut(QKeySequence("Ctrl+E"));
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExportSelected);
    
    fileMenu->addSeparator();
    
    QAction* quitAction = fileMenu->addAction(tr("&Quit"));
    quitAction->setShortcut(QKeySequence("Ctrl+Q"));
    connect(quitAction, &QAction::triggered, this, &MainWindow::onQuit);
    
    // Edit menu
    QMenu* editMenu = menuBar->addMenu(tr("&Edit"));
    
    QAction* selectAllAction = editMenu->addAction(tr("Select &All"));
    selectAllAction->setShortcut(QKeySequence("Ctrl+A"));
    connect(selectAllAction, &QAction::triggered, this, &MainWindow::onSelectAll);
    
    QAction* deselectAction = editMenu->addAction(tr("&Deselect All"));
    deselectAction->setShortcut(QKeySequence("Ctrl+D"));
    connect(deselectAction, &QAction::triggered, this, &MainWindow::onDeselectAll);
    
    editMenu->addSeparator();
    
    QAction* deleteAction = editMenu->addAction(tr("&Delete Selected"));
    deleteAction->setShortcut(QKeySequence("Delete"));
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteSelected);
    
    // View menu
    QMenu* viewMenu = menuBar->addMenu(tr("&View"));
    
    QAction* gridAction = viewMenu->addAction(tr("&Grid View"));
    gridAction->setShortcut(QKeySequence("Ctrl+1"));
    connect(gridAction, &QAction::triggered, this, &MainWindow::showGridView);
    
    QAction* listAction = viewMenu->addAction(tr("&List View"));
    listAction->setShortcut(QKeySequence("Ctrl+2"));
    connect(listAction, &QAction::triggered, this, &MainWindow::showListView);
    
    viewMenu->addSeparator();
    
    QAction* previewAction = viewMenu->addAction(tr("&Preview Panel"));
    previewAction->setCheckable(true);
    previewAction->setChecked(true);
    connect(previewAction, &QAction::triggered, this, &MainWindow::onTogglePreview);
    
    QAction* editorAction = viewMenu->addAction(tr("&Editor Panel"));
    editorAction->setCheckable(true);
    editorAction->setChecked(true);
    connect(editorAction, &QAction::triggered, this, &MainWindow::onToggleEditor);
    
    QAction* libraryAction = viewMenu->addAction(tr("&Library Panel"));
    libraryAction->setCheckable(true);
    libraryAction->setChecked(true);
    connect(libraryAction, &QAction::triggered, this, &MainWindow::onToggleLibrary);
    
    QAction* searchAction = viewMenu->addAction(tr("&Search Panel"));
    searchAction->setCheckable(true);
    searchAction->setChecked(true);
    searchAction->setShortcut(QKeySequence("Ctrl+F"));
    connect(searchAction, &QAction::triggered, this, &MainWindow::onToggleSearch);
    
    viewMenu->addSeparator();
    
    QAction* fullscreenAction = viewMenu->addAction(tr("F&ullscreen"));
    fullscreenAction->setShortcut(QKeySequence("F11"));
    connect(fullscreenAction, &QAction::triggered, this, &MainWindow::onFullscreen);
    
    viewMenu->addSeparator();
    
    QAction* slideshowAction = viewMenu->addAction(tr("Start S&lideshow"));
    slideshowAction->setShortcut(QKeySequence("F5"));
    connect(slideshowAction, &QAction::triggered, this, &MainWindow::onStartSlideshow);
    
    viewMenu->addSeparator();
    
    QAction* zoomInAction = viewMenu->addAction(tr("Zoom &In"));
    zoomInAction->setShortcut(QKeySequence("Ctrl++"));
    connect(zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    
    QAction* zoomOutAction = viewMenu->addAction(tr("Zoom &Out"));
    zoomOutAction->setShortcut(QKeySequence("Ctrl+-"));
    connect(zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    
    // Tools menu
    QMenu* toolsMenu = menuBar->addMenu(tr("&Tools"));
    
    QAction* genThumbsAction = toolsMenu->addAction(tr("&Generate Thumbnails"));
    connect(genThumbsAction, &QAction::triggered, this, &MainWindow::onGenerateThumbnails);
    
    QAction* clearCacheAction = toolsMenu->addAction(tr("&Clear Thumbnail Cache"));
    connect(clearCacheAction, &QAction::triggered, this, &MainWindow::onClearThumbnailCache);
    
    toolsMenu->addSeparator();
    
    QAction* duplicatesAction = toolsMenu->addAction(tr("Find &Duplicates"));
    connect(duplicatesAction, &QAction::triggered, this, &MainWindow::onFindDuplicates);
    
    // Help menu
    QMenu* helpMenu = menuBar->addMenu(tr("&Help"));
    
    QAction* shortcutsAction = helpMenu->addAction(tr("&Keyboard Shortcuts"));
    shortcutsAction->setShortcut(QKeySequence("F1"));
    connect(shortcutsAction, &QAction::triggered, this, &MainWindow::onKeyboardShortcuts);
    
    helpMenu->addSeparator();
    
    QAction* aboutAction = helpMenu->addAction(tr("&About MediaStudio"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::setupToolBar()
{
    QToolBar* toolBar = addToolBar(tr("Main Toolbar"));
    toolBar->setObjectName("MainToolBar");
    toolBar->setMovable(false);
    
    toolBar->addAction(tr("Add Folder"), this, &MainWindow::onAddFolder);
    toolBar->addSeparator();
    toolBar->addAction(tr("Grid"), this, &MainWindow::showGridView);
    toolBar->addAction(tr("List"), this, &MainWindow::showListView);
    toolBar->addSeparator();
    toolBar->addAction(tr("Refresh"), this, &MainWindow::refreshLibrary);
}

void MainWindow::setupStatusBar()
{
    QStatusBar* status = statusBar();
    
    m_statusLabel = new QLabel(tr("Ready"));
    status->addWidget(m_statusLabel, 1);
    
    m_progressBar = new QProgressBar();
    m_progressBar->setMaximumWidth(200);
    m_progressBar->setVisible(false);
    status->addPermanentWidget(m_progressBar);
}

void MainWindow::setupDockWidgets()
{
    // Library panel (left)
    m_libraryDock = new QDockWidget(tr("Library"), this);
    m_libraryDock->setObjectName("LibraryDock");
    m_libraryPanel = new LibraryPanel(this);
    m_libraryDock->setWidget(m_libraryPanel);
    addDockWidget(Qt::LeftDockWidgetArea, m_libraryDock);
    
    // Search panel (left, below library)
    m_searchDock = new QDockWidget(tr("Search & Filters"), this);
    m_searchDock->setObjectName("SearchDock");
    m_searchPanel = new SearchPanel(this);
    m_searchDock->setWidget(m_searchPanel);
    addDockWidget(Qt::LeftDockWidgetArea, m_searchDock);
    
    // Preview panel (right)
    m_previewDock = new QDockWidget(tr("Preview"), this);
    m_previewDock->setObjectName("PreviewDock");
    m_previewPanel = new PreviewPanel(this);
    m_previewDock->setWidget(m_previewPanel);
    addDockWidget(Qt::RightDockWidgetArea, m_previewDock);
    
    // Editor panel (right, below preview)
    m_editorDock = new QDockWidget(tr("Metadata"), this);
    m_editorDock->setObjectName("EditorDock");
    m_editorPanel = new EditorPanel(this);
    m_editorDock->setWidget(m_editorPanel);
    addDockWidget(Qt::RightDockWidgetArea, m_editorDock);
    
    // Collections panel (left, below search)
    m_collectionsDock = new QDockWidget(tr("Collections"), this);
    m_collectionsDock->setObjectName("CollectionsDock");
    m_collectionsPanel = new CollectionPanel(this);
    m_collectionsPanel->setModel(m_collectionModel);
    m_collectionsDock->setWidget(m_collectionsPanel);
    addDockWidget(Qt::LeftDockWidgetArea, m_collectionsDock);
}

void MainWindow::setupConnections()
{
    // Scanner
    connect(m_scanner, &MediaScanner::started, this, &MainWindow::onScanStarted);
    connect(m_scanner, &MediaScanner::progress, this, &MainWindow::onScanProgress);
    connect(m_scanner, &MediaScanner::finished, this, &MainWindow::onScanFinished);
    
    // Grid view selection
    connect(m_gridView, &MediaGrid::selectionChanged, this, &MainWindow::onSelectionChanged);
    connect(m_listView, &MediaList::selectionChanged, this, &MainWindow::onSelectionChanged);
    
    // Search panel
    connect(m_searchPanel, &SearchPanel::searchTextChanged, this, &MainWindow::onSearchTextChanged);
    connect(m_searchPanel, &SearchPanel::filtersChanged, this, &MainWindow::onFilterChanged);
    
    // Library panel
    connect(m_libraryPanel, &LibraryPanel::folderSelected, [this](const QString& path) {
        m_scanner->scanFolder(path);
    });
    connect(m_libraryPanel, &LibraryPanel::addFolderRequested, this, &MainWindow::onAddFolder);
    
    // Model updates
    connect(m_mediaModel, &MediaItemModel::itemCountChanged, this, &MainWindow::updateStatusBar);
    
    // Thumbnail ready
    connect(&ThumbnailGenerator::instance(), &ThumbnailGenerator::thumbnailReady,
            [this](const QString& path, const QPixmap& thumb) {
        Q_UNUSED(thumb)
        // Find and update the item in the model
        auto item = Database::instance().getMediaItemByPath(path);
        if (item) {
            m_mediaModel->updateMediaItem(item);
        }
    });
}

void MainWindow::loadSettings()
{
    Settings& settings = Settings::instance();
    
    QByteArray geometry = settings.windowGeometry();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    
    QByteArray state = settings.windowState();
    if (!state.isEmpty()) {
        restoreState(state);
    }
    
    // Load library paths
    m_libraryPanel->setFolders(Database::instance().getLibraryPaths());
}

void MainWindow::saveSettings()
{
    Settings& settings = Settings::instance();
    settings.setWindowGeometry(saveGeometry());
    settings.setWindowState(saveState());
    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::updateStatusBar()
{
    int count = m_mediaModel->rowCount();
    m_statusLabel->setText(tr("%1 items").arg(count));
}

// Public slots

void MainWindow::addLibraryFolder(const QString& path)
{
    QString folderPath = path;
    if (folderPath.isEmpty()) {
        folderPath = QFileDialog::getExistingDirectory(
            this, tr("Select Media Folder"),
            QDir::homePath()
        );
    }
    
    if (folderPath.isEmpty()) return;
    
    Database::instance().addLibraryPath(folderPath);
    Settings::instance().addLibraryPath(folderPath);
    m_libraryPanel->addFolder(folderPath);
    m_scanner->scanFolder(folderPath);
}

void MainWindow::removeLibraryFolder()
{
    QString path = m_libraryPanel->selectedFolder();
    if (path.isEmpty()) return;
    
    int result = QMessageBox::question(
        this, tr("Remove Folder"),
        tr("Remove '%1' from library?\n\nMedia files will not be deleted.").arg(path)
    );
    
    if (result == QMessageBox::Yes) {
        Database::instance().removeLibraryPath(path);
        Settings::instance().removeLibraryPath(path);
        m_libraryPanel->removeFolder(path);
    }
}

void MainWindow::refreshLibrary()
{
    QStringList paths = Database::instance().getLibraryPaths();
    if (!paths.isEmpty()) {
        m_scanner->scanFolders(paths);
    }
}

void MainWindow::showGridView()
{
    m_viewStack->setCurrentWidget(m_gridView);
    Settings::instance().setViewMode("grid");
}

void MainWindow::showListView()
{
    m_viewStack->setCurrentWidget(m_listView);
    Settings::instance().setViewMode("list");
}

// Private slots - File menu

void MainWindow::onAddFolder()
{
    addLibraryFolder();
}

void MainWindow::onRemoveFolder()
{
    removeLibraryFolder();
}

void MainWindow::onImportFiles()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this, tr("Import Media Files"),
        QDir::homePath(),
        tr("Media Files (*.jpg *.jpeg *.png *.heic *.mp4 *.mkv *.avi *.mov)")
    );
    
    // TODO: Implement file import
    Q_UNUSED(files)
}

void MainWindow::onExportSelected()
{
    // TODO: Implement export
}

void MainWindow::onQuit()
{
    close();
}

// Edit menu

void MainWindow::onSelectAll()
{
    m_gridView->selectAll();
}

void MainWindow::onDeselectAll()
{
    m_gridView->clearSelection();
    m_listView->clearSelection();
}

void MainWindow::onDeleteSelected()
{
    QModelIndexList selected = m_gridView->selectionModel()->selectedIndexes();
    if (selected.isEmpty()) {
        selected = m_listView->selectionModel()->selectedIndexes();
    }
    
    if (selected.isEmpty()) return;
    
    int result = QMessageBox::question(
        this, tr("Delete Items"),
        tr("Remove %1 item(s) from library?\n\nMedia files will not be deleted.").arg(selected.size())
    );
    
    if (result == QMessageBox::Yes) {
        for (const QModelIndex& idx : selected) {
            qint64 id = idx.data(MediaItemModel::IdRole).toLongLong();
            Database::instance().deleteMediaItem(id);
            m_mediaModel->removeMediaItem(id);
        }
    }
}

// View menu

void MainWindow::onTogglePreview()
{
    m_previewDock->setVisible(!m_previewDock->isVisible());
}

void MainWindow::onToggleEditor()
{
    m_editorDock->setVisible(!m_editorDock->isVisible());
}

void MainWindow::onToggleLibrary()
{
    m_libraryDock->setVisible(!m_libraryDock->isVisible());
}

void MainWindow::onToggleSearch()
{
    m_searchDock->setVisible(!m_searchDock->isVisible());
}

void MainWindow::onFullscreen()
{
    if (isFullScreen()) {
        showNormal();
    } else {
        showFullScreen();
    }
}

void MainWindow::onZoomIn()
{
    int size = Settings::instance().thumbnailSize();
    Settings::instance().setThumbnailSize(size + 32);
    m_gridView->setThumbnailSize(size + 32);
}

void MainWindow::onZoomOut()
{
    int size = Settings::instance().thumbnailSize();
    Settings::instance().setThumbnailSize(size - 32);
    m_gridView->setThumbnailSize(size - 32);
}

// Tools menu

void MainWindow::onGenerateThumbnails()
{
    // Get all media items without thumbnails
    auto items = Database::instance().getAllMediaItems();
    QStringList paths;
    for (const auto& item : items) {
        paths << item->path();
    }
    ThumbnailGenerator::instance().generateBatch(paths);
}

void MainWindow::onClearThumbnailCache()
{
    int result = QMessageBox::question(
        this, tr("Clear Cache"),
        tr("Clear all cached thumbnails?\n\nThey will be regenerated as needed.")
    );
    
    if (result == QMessageBox::Yes) {
        ThumbnailGenerator::instance().clearCache();
        ThumbnailGenerator::instance().clearDiskCache();
        m_mediaModel->loadFromDatabase(); // Refresh views
    }
}

void MainWindow::onFindDuplicates()
{
    DuplicatesDialog* dialog = new DuplicatesDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void MainWindow::onToggleCollections()
{
    m_collectionsDock->setVisible(!m_collectionsDock->isVisible());
}

void MainWindow::onStartSlideshow()
{
    auto items = m_mediaModel->allItems();
    if (items.isEmpty()) {
        QMessageBox::information(this, tr("Slideshow"), 
            tr("No images to show in slideshow."));
        return;
    }
    
    // Get starting index from selection
    int startIndex = 0;
    QModelIndexList selected = m_gridView->selectionModel()->selectedIndexes();
    if (!selected.isEmpty()) {
        startIndex = selected.first().row();
    }
    
    SlideshowWindow* slideshow = new SlideshowWindow(this);
    slideshow->setMediaItems(items);
    slideshow->start(startIndex);
}

// Help menu

void MainWindow::onAbout()
{
    QMessageBox::about(this, tr("About MediaStudio"),
        tr("<h2>MediaStudio</h2>"
           "<p>Version 1.0.0</p>"
           "<p>A high-performance cross-platform media organizer.</p>"
           "<p>Built with C++ and Qt 6.</p>"
           "<p>&copy; 2024 MediaStudio</p>"));
}

void MainWindow::onKeyboardShortcuts()
{
    QMessageBox::information(this, tr("Keyboard Shortcuts"),
        tr("<b>Navigation</b><br>"
           "Ctrl+1 - Grid View<br>"
           "Ctrl+2 - List View<br>"
           "Ctrl+F - Search<br>"
           "F11 - Fullscreen<br><br>"
           "<b>Files</b><br>"
           "Ctrl+O - Add Folder<br>"
           "Ctrl+I - Import Files<br>"
           "Delete - Remove Selected<br><br>"
           "<b>Zoom</b><br>"
           "Ctrl++ - Zoom In<br>"
           "Ctrl+- - Zoom Out"));
}

// Scanner signals

void MainWindow::onScanStarted()
{
    m_progressBar->setVisible(true);
    m_progressBar->setValue(0);
    m_statusLabel->setText(tr("Scanning..."));
}

void MainWindow::onScanProgress(int current, int total)
{
    m_progressBar->setMaximum(total);
    m_progressBar->setValue(current);
    m_statusLabel->setText(tr("Scanning... %1 of %2").arg(current).arg(total));
}

void MainWindow::onScanFinished(int total)
{
    m_progressBar->setVisible(false);
    m_statusLabel->setText(tr("Scan complete: %1 files").arg(total));
    m_mediaModel->loadFromDatabase();
}

// Selection

void MainWindow::onSelectionChanged()
{
    QModelIndexList selected = m_gridView->selectionModel()->selectedIndexes();
    if (selected.isEmpty()) {
        selected = m_listView->selectionModel()->selectedIndexes();
    }
    
    if (selected.size() == 1) {
        auto item = m_mediaModel->itemAt(selected.first().row());
        if (item) {
            m_previewPanel->setMediaItem(item);
            m_editorPanel->setMediaItem(item);
        }
    } else {
        m_previewPanel->clear();
        m_editorPanel->clear();
    }
    
    m_statusLabel->setText(tr("%1 selected").arg(selected.size()));
}

// Search/Filter

void MainWindow::onSearchTextChanged(const QString& text)
{
    m_currentSearchText = text;
    applySearch();
}

void MainWindow::onFilterChanged()
{
    m_currentTypeFilter = m_searchPanel->typeFilter();
    m_currentRatingFilter = m_searchPanel->ratingFilter();
    applySearch();
}

void MainWindow::applySearch()
{
    m_mediaModel->loadWithFilter(
        m_currentSearchText,
        m_currentTypeFilter,
        m_currentRatingFilter
    );
}
