#ifndef MEDIALIST_H
#define MEDIALIST_H

#include <QTableView>

class MediaItemModel;

/**
 * @brief Table view for displaying media items
 */
class MediaList : public QTableView
{
    Q_OBJECT

public:
    explicit MediaList(QWidget* parent = nullptr);
    
    void setModel(MediaItemModel* model);

signals:
    void selectionChanged();
    void itemDoubleClicked(qint64 id);

protected:
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    void setupUI();
};

#endif // MEDIALIST_H
