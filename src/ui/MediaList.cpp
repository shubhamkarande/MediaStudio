#include "MediaList.h"
#include "models/MediaItemModel.h"

#include <QHeaderView>
#include <QContextMenuEvent>
#include <QMenu>

MediaList::MediaList(QWidget* parent)
    : QTableView(parent)
{
    setupUI();
}

void MediaList::setupUI()
{
    // Selection behavior
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    
    // Visual settings
    setShowGrid(false);
    setAlternatingRowColors(true);
    setSortingEnabled(true);
    
    // Header
    horizontalHeader()->setStretchLastSection(true);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    verticalHeader()->setVisible(false);
    verticalHeader()->setDefaultSectionSize(50);
    
    // Scrolling
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    
    // Double-click
    connect(this, &QTableView::doubleClicked, [this](const QModelIndex& index) {
        if (index.isValid()) {
            emit itemDoubleClicked(index.data(MediaItemModel::IdRole).toLongLong());
        }
    });
}

void MediaList::setModel(MediaItemModel* model)
{
    QTableView::setModel(model);
    
    if (selectionModel()) {
        connect(selectionModel(), &QItemSelectionModel::selectionChanged,
                this, &MediaList::selectionChanged);
    }
}

void MediaList::contextMenuEvent(QContextMenuEvent* event)
{
    QModelIndex index = indexAt(event->pos());
    if (!index.isValid()) return;
    
    QMenu menu(this);
    menu.addAction(tr("Open"));
    menu.addAction(tr("Open in Explorer"));
    menu.addSeparator();
    menu.addAction(tr("Delete"));
    menu.exec(event->globalPos());
}
