#ifndef COLLECTIONPANEL_H
#define COLLECTIONPANEL_H

#include <QWidget>

class CollectionModel;
class QListView;
class QPushButton;
class QMenu;

/**
 * @brief Panel for displaying and managing collections
 */
class CollectionPanel : public QWidget
{
    Q_OBJECT

public:
    explicit CollectionPanel(QWidget* parent = nullptr);
    
    void setModel(CollectionModel* model);
    qint64 selectedCollectionId() const;

signals:
    void collectionSelected(qint64 id);
    void createCollectionRequested();
    void deleteCollectionRequested(qint64 id);

private slots:
    void onItemClicked(const QModelIndex& index);
    void onContextMenu(const QPoint& pos);
    void onCreateCollection();
    void onCreateSmartCollection();

private:
    void setupUI();
    
    QListView* m_listView = nullptr;
    QPushButton* m_addButton = nullptr;
    CollectionModel* m_model = nullptr;
};

#endif // COLLECTIONPANEL_H
