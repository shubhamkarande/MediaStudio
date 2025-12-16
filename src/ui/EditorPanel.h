#ifndef EDITORPANEL_H
#define EDITORPANEL_H

#include <QWidget>
#include <memory>

class MediaItem;
class QLineEdit;
class QTextEdit;
class QListWidget;
class StarRatingWidget;
class QPushButton;

/**
 * @brief Metadata editor panel for media items
 */
class EditorPanel : public QWidget
{
    Q_OBJECT

public:
    explicit EditorPanel(QWidget* parent = nullptr);
    
public slots:
    void setMediaItem(std::shared_ptr<MediaItem> item);
    void clear();

signals:
    void metadataChanged(qint64 id);

private slots:
    void onSave();
    void onAddTag();
    void onRemoveTag();

private:
    void setupUI();
    void loadTags();
    void setEnabled(bool enabled);
    
    QLineEdit* m_titleEdit = nullptr;
    QTextEdit* m_descriptionEdit = nullptr;
    StarRatingWidget* m_ratingWidget = nullptr;
    QListWidget* m_tagsList = nullptr;
    QLineEdit* m_newTagEdit = nullptr;
    QPushButton* m_addTagButton = nullptr;
    QPushButton* m_removeTagButton = nullptr;
    QPushButton* m_saveButton = nullptr;
    
    std::shared_ptr<MediaItem> m_currentItem;
};

#endif // EDITORPANEL_H
