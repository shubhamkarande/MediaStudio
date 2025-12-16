#include "DuplicatesDialog.h"
#include "core/DuplicateFinder.h"
#include "core/Database.h"
#include "models/MediaItem.h"
#include "utils/FileUtils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QProgressBar>
#include <QLabel>
#include <QSplitter>
#include <QMessageBox>

DuplicatesDialog::DuplicatesDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Find Duplicates"));
    setMinimumSize(700, 500);
    
    m_finder = new DuplicateFinder(this);
    
    setupUI();
    
    connect(m_finder, &DuplicateFinder::started, this, &DuplicatesDialog::onScanStarted);
    connect(m_finder, &DuplicateFinder::progress, this, &DuplicatesDialog::onScanProgress);
    connect(m_finder, &DuplicateFinder::finished, this, &DuplicatesDialog::onScanFinished);
}

DuplicatesDialog::~DuplicatesDialog()
{
}

void DuplicatesDialog::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    
    // Status and progress
    QHBoxLayout* statusLayout = new QHBoxLayout();
    m_statusLabel = new QLabel(tr("Click 'Scan' to find duplicate files"));
    statusLayout->addWidget(m_statusLabel, 1);
    
    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_progressBar->setMaximumWidth(200);
    statusLayout->addWidget(m_progressBar);
    
    layout->addLayout(statusLayout);
    
    // Splitter with two lists
    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    
    // Group list
    m_groupList = new QListWidget();
    m_groupList->setMinimumWidth(200);
    connect(m_groupList, &QListWidget::currentRowChanged, this, &DuplicatesDialog::onGroupSelected);
    splitter->addWidget(m_groupList);
    
    // Item list (files in selected group)
    m_itemList = new QListWidget();
    m_itemList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    splitter->addWidget(m_itemList);
    
    splitter->setSizes({250, 450});
    layout->addWidget(splitter, 1);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_scanButton = new QPushButton(tr("Scan for Duplicates"));
    connect(m_scanButton, &QPushButton::clicked, this, &DuplicatesDialog::startScan);
    buttonLayout->addWidget(m_scanButton);
    
    buttonLayout->addStretch();
    
    m_deleteButton = new QPushButton(tr("Delete Selected"));
    m_deleteButton->setEnabled(false);
    connect(m_deleteButton, &QPushButton::clicked, this, &DuplicatesDialog::onDeleteSelected);
    buttonLayout->addWidget(m_deleteButton);
    
    QPushButton* closeButton = new QPushButton(tr("Close"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
    buttonLayout->addWidget(closeButton);
    
    layout->addLayout(buttonLayout);
}

void DuplicatesDialog::startScan()
{
    m_groupList->clear();
    m_itemList->clear();
    m_finder->findDuplicates();
}

void DuplicatesDialog::onScanStarted()
{
    m_progressBar->setVisible(true);
    m_progressBar->setValue(0);
    m_scanButton->setEnabled(false);
    m_statusLabel->setText(tr("Scanning..."));
}

void DuplicatesDialog::onScanProgress(int current, int total)
{
    m_progressBar->setMaximum(total);
    m_progressBar->setValue(current);
    m_statusLabel->setText(tr("Scanning... %1/%2").arg(current).arg(total));
}

void DuplicatesDialog::onScanFinished(int groupCount, qint64 totalSize)
{
    m_progressBar->setVisible(false);
    m_scanButton->setEnabled(true);
    
    if (groupCount == 0) {
        m_statusLabel->setText(tr("No duplicates found"));
        return;
    }
    
    m_statusLabel->setText(tr("Found %1 duplicate groups (%2 can be freed)")
        .arg(groupCount)
        .arg(FileUtils::formatFileSize(totalSize)));
    
    // Populate group list
    const auto& groups = m_finder->duplicateGroups();
    for (int i = 0; i < groups.size(); ++i) {
        const auto& group = groups[i];
        QString text = tr("Group %1 (%2 files, %3)")
            .arg(i + 1)
            .arg(group.items.size())
            .arg(FileUtils::formatFileSize(group.totalSize));
        m_groupList->addItem(text);
    }
}

void DuplicatesDialog::onGroupSelected(int index)
{
    m_itemList->clear();
    m_deleteButton->setEnabled(false);
    
    if (index < 0) return;
    
    const auto& groups = m_finder->duplicateGroups();
    if (index >= groups.size()) return;
    
    const auto& group = groups[index];
    
    for (const auto& item : group.items) {
        QListWidgetItem* listItem = new QListWidgetItem();
        listItem->setText(QString("%1\n%2")
            .arg(item->path())
            .arg(item->fileSizeFormatted()));
        listItem->setData(Qt::UserRole, item->id());
        m_itemList->addItem(listItem);
    }
    
    m_deleteButton->setEnabled(true);
}

void DuplicatesDialog::onDeleteSelected()
{
    QList<QListWidgetItem*> selected = m_itemList->selectedItems();
    if (selected.isEmpty()) {
        QMessageBox::information(this, tr("Delete"), 
            tr("Select files to delete. Keep at least one copy!"));
        return;
    }
    
    // Check we're not deleting all
    if (selected.size() >= m_itemList->count()) {
        QMessageBox::warning(this, tr("Delete"), 
            tr("Cannot delete all copies. Keep at least one!"));
        return;
    }
    
    int result = QMessageBox::question(this, tr("Delete Files"),
        tr("Delete %1 selected file(s)?\n\nThis cannot be undone!").arg(selected.size()));
    
    if (result != QMessageBox::Yes) return;
    
    for (QListWidgetItem* item : selected) {
        qint64 id = item->data(Qt::UserRole).toLongLong();
        auto mediaItem = Database::instance().getMediaItem(id);
        if (mediaItem) {
            // Delete from disk
            FileUtils::deleteFile(mediaItem->path());
            // Remove from database
            Database::instance().deleteMediaItem(id);
        }
    }
    
    // Refresh the current group
    int currentGroup = m_groupList->currentRow();
    startScan(); // Re-scan to update
    if (currentGroup >= 0 && currentGroup < m_groupList->count()) {
        m_groupList->setCurrentRow(currentGroup);
    }
}
