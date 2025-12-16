#ifndef MEDIAGRID_H
#define MEDIAGRID_H

#include <QListView>

class MediaItemModel;

/**
 * @brief Grid view for displaying media thumbnails
 * 
 * Uses virtualized scrolling for performance with large libraries.
 */
class MediaGrid : public QListView
{
    Q_OBJECT

public:
    explicit MediaGrid(QWidget* parent = nullptr);
    
    void setModel(MediaItemModel* model);
    void setThumbnailSize(int size);
    int thumbnailSize() const { return m_thumbnailSize; }

signals:
    void selectionChanged();
    void itemDoubleClicked(qint64 id);

protected:
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onDoubleClicked(const QModelIndex& index);

private:
    void setupUI();
    void updateGridSize();
    
    int m_thumbnailSize = 256;
    int m_spacing = 10;
};

#endif // MEDIAGRID_H
