#include "MediaGrid.h"
#include "ThumbnailDelegate.h"
#include "models/MediaItemModel.h"

#include <QContextMenuEvent>
#include <QMenu>
#include <QScrollBar>

MediaGrid::MediaGrid(QWidget* parent)
    : QListView(parent)
{
    setupUI();
}

void MediaGrid::setupUI()
{
    // Grid view mode
    setViewMode(QListView::IconMode);
    setResizeMode(QListView::Adjust);
    setMovement(QListView::Static);
    setWrapping(true);
    setUniformItemSizes(true);
    
    // Enable smooth scrolling
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    verticalScrollBar()->setSingleStep(20);
    
    // Selection
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectItems);
    
    // Drag and drop
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    
    // Visual settings
    setSpacing(m_spacing);
    updateGridSize();
    
    // Custom delegate for thumbnails
    setItemDelegate(new ThumbnailDelegate(m_thumbnailSize, this));
    
    // Signals
    connect(this, &QListView::doubleClicked, this, &MediaGrid::onDoubleClicked);
    connect(selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MediaGrid::selectionChanged);
}

void MediaGrid::setModel(MediaItemModel* model)
{
    QListView::setModel(model);
    
    // Reconnect selection signal
    if (selectionModel()) {
        connect(selectionModel(), &QItemSelectionModel::selectionChanged,
                this, &MediaGrid::selectionChanged);
    }
}

void MediaGrid::setThumbnailSize(int size)
{
    size = qBound(64, size, 512);
    if (m_thumbnailSize != size) {
        m_thumbnailSize = size;
        updateGridSize();
        
        // Update delegate
        if (auto delegate = qobject_cast<ThumbnailDelegate*>(itemDelegate())) {
            delegate->setThumbnailSize(size);
        }
        
        // Force relayout
        doItemsLayout();
    }
}

void MediaGrid::updateGridSize()
{
    int itemSize = m_thumbnailSize + 40; // Extra for label
    setGridSize(QSize(itemSize, itemSize));
    setIconSize(QSize(m_thumbnailSize, m_thumbnailSize));
}

void MediaGrid::contextMenuEvent(QContextMenuEvent* event)
{
    QModelIndex index = indexAt(event->pos());
    if (!index.isValid()) return;
    
    QMenu menu(this);
    
    menu.addAction(tr("Open"), [this, index]() {
        emit itemDoubleClicked(index.data(MediaItemModel::IdRole).toLongLong());
    });
    
    menu.addAction(tr("Open in Explorer"), [index]() {
        QString path = index.data(MediaItemModel::PathRole).toString();
        // TODO: Open file location
        Q_UNUSED(path)
    });
    
    menu.addSeparator();
    
    menu.addAction(tr("Delete"), [this]() {
        // Emit delete action
    });
    
    menu.exec(event->globalPos());
}

void MediaGrid::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        QModelIndexList selected = selectionModel()->selectedIndexes();
        if (selected.size() == 1) {
            emit itemDoubleClicked(selected.first().data(MediaItemModel::IdRole).toLongLong());
        }
    } else {
        QListView::keyPressEvent(event);
    }
}

void MediaGrid::onDoubleClicked(const QModelIndex& index)
{
    if (index.isValid()) {
        emit itemDoubleClicked(index.data(MediaItemModel::IdRole).toLongLong());
    }
}
