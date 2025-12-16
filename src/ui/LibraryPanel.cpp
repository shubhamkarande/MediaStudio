#include "LibraryPanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QFileInfo>

LibraryPanel::LibraryPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void LibraryPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    
    m_folderList = new QListWidget();
    connect(m_folderList, &QListWidget::itemDoubleClicked, [this](QListWidgetItem* item) {
        emit folderSelected(item->data(Qt::UserRole).toString());
    });
    layout->addWidget(m_folderList, 1);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_addButton = new QPushButton(tr("Add"));
    connect(m_addButton, &QPushButton::clicked, this, &LibraryPanel::addFolderRequested);
    buttonLayout->addWidget(m_addButton);
    
    m_removeButton = new QPushButton(tr("Remove"));
    connect(m_removeButton, &QPushButton::clicked, [this]() {
        QString path = selectedFolder();
        if (!path.isEmpty()) {
            emit removeFolderRequested(path);
        }
    });
    buttonLayout->addWidget(m_removeButton);
    
    layout->addLayout(buttonLayout);
}

void LibraryPanel::setFolders(const QStringList& folders)
{
    m_folderList->clear();
    for (const QString& folder : folders) {
        addFolder(folder);
    }
}

void LibraryPanel::addFolder(const QString& folder)
{
    QListWidgetItem* item = new QListWidgetItem();
    
    // Show just the folder name, but store full path
    QFileInfo info(folder);
    item->setText(info.fileName().isEmpty() ? folder : info.fileName());
    item->setData(Qt::UserRole, folder);
    item->setToolTip(folder);
    item->setIcon(style()->standardIcon(QStyle::SP_DirIcon));
    
    m_folderList->addItem(item);
}

void LibraryPanel::removeFolder(const QString& folder)
{
    for (int i = 0; i < m_folderList->count(); ++i) {
        if (m_folderList->item(i)->data(Qt::UserRole).toString() == folder) {
            delete m_folderList->takeItem(i);
            break;
        }
    }
}

QString LibraryPanel::selectedFolder() const
{
    QListWidgetItem* item = m_folderList->currentItem();
    if (item) {
        return item->data(Qt::UserRole).toString();
    }
    return QString();
}
