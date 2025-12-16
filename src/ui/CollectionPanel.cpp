#include "CollectionPanel.h"
#include "models/CollectionModel.h"
#include "models/Collection.h"

#include <QVBoxLayout>
#include <QListView>
#include <QPushButton>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>

#include "core/Database.h"

CollectionPanel::CollectionPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void CollectionPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    
    m_listView = new QListView();
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    connect(m_listView, &QListView::clicked, this, &CollectionPanel::onItemClicked);
    connect(m_listView, &QListView::customContextMenuRequested, 
            this, &CollectionPanel::onContextMenu);
    
    layout->addWidget(m_listView, 1);
    
    // Add button with menu
    m_addButton = new QPushButton(tr("+ New Collection"));
    
    QMenu* addMenu = new QMenu(this);
    addMenu->addAction(tr("Manual Collection"), this, &CollectionPanel::onCreateCollection);
    addMenu->addAction(tr("Smart Collection"), this, &CollectionPanel::onCreateSmartCollection);
    m_addButton->setMenu(addMenu);
    
    layout->addWidget(m_addButton);
}

void CollectionPanel::setModel(CollectionModel* model)
{
    m_model = model;
    m_listView->setModel(model);
}

qint64 CollectionPanel::selectedCollectionId() const
{
    QModelIndex index = m_listView->currentIndex();
    if (index.isValid() && m_model) {
        return m_model->collectionAt(index.row())->id();
    }
    return 0;
}

void CollectionPanel::onItemClicked(const QModelIndex& index)
{
    if (index.isValid() && m_model) {
        auto collection = m_model->collectionAt(index.row());
        if (collection) {
            emit collectionSelected(collection->id());
        }
    }
}

void CollectionPanel::onContextMenu(const QPoint& pos)
{
    QModelIndex index = m_listView->indexAt(pos);
    if (!index.isValid()) return;
    
    auto collection = m_model->collectionAt(index.row());
    if (!collection || collection->id() < 0) {
        // Built-in collections can't be deleted
        return;
    }
    
    QMenu menu(this);
    menu.addAction(tr("Rename"), [this, collection]() {
        bool ok;
        QString name = QInputDialog::getText(
            this, tr("Rename Collection"),
            tr("New name:"), QLineEdit::Normal,
            collection->name(), &ok
        );
        if (ok && !name.isEmpty()) {
            collection->setName(name);
            Database::instance().updateCollection(collection);
            m_model->updateCollection(collection);
        }
    });
    
    menu.addAction(tr("Delete"), [this, collection]() {
        int result = QMessageBox::question(
            this, tr("Delete Collection"),
            tr("Delete '%1'?\n\nMedia files will not be affected.").arg(collection->name())
        );
        if (result == QMessageBox::Yes) {
            Database::instance().deleteCollection(collection->id());
            m_model->removeCollection(collection->id());
            emit deleteCollectionRequested(collection->id());
        }
    });
    
    menu.exec(m_listView->mapToGlobal(pos));
}

void CollectionPanel::onCreateCollection()
{
    bool ok;
    QString name = QInputDialog::getText(
        this, tr("New Collection"),
        tr("Collection name:"), QLineEdit::Normal,
        QString(), &ok
    );
    
    if (ok && !name.isEmpty()) {
        auto collection = std::make_shared<Collection>();
        collection->setName(name);
        collection->setType(Collection::Manual);
        collection->setCreatedAt(QDateTime::currentDateTime());
        
        qint64 id = Database::instance().insertCollection(collection);
        collection->setId(id);
        m_model->addCollection(collection);
        
        emit createCollectionRequested();
    }
}

void CollectionPanel::onCreateSmartCollection()
{
    // For now, just create with default filters
    // TODO: Add smart collection editor dialog
    bool ok;
    QString name = QInputDialog::getText(
        this, tr("New Smart Collection"),
        tr("Collection name:"), QLineEdit::Normal,
        QString(), &ok
    );
    
    if (ok && !name.isEmpty()) {
        auto collection = std::make_shared<Collection>();
        collection->setName(name);
        collection->setType(Collection::Smart);
        collection->setCreatedAt(QDateTime::currentDateTime());
        
        qint64 id = Database::instance().insertCollection(collection);
        collection->setId(id);
        m_model->addCollection(collection);
        
        emit createCollectionRequested();
    }
}
