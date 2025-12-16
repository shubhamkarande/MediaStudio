#ifndef LIBRARYPANEL_H
#define LIBRARYPANEL_H

#include <QWidget>

class QListWidget;
class QPushButton;

/**
 * @brief Library panel showing folder list
 */
class LibraryPanel : public QWidget
{
    Q_OBJECT

public:
    explicit LibraryPanel(QWidget* parent = nullptr);
    
    void setFolders(const QStringList& folders);
    void addFolder(const QString& folder);
    void removeFolder(const QString& folder);
    QString selectedFolder() const;

signals:
    void folderSelected(const QString& path);
    void addFolderRequested();
    void removeFolderRequested(const QString& path);

private:
    void setupUI();
    
    QListWidget* m_folderList = nullptr;
    QPushButton* m_addButton = nullptr;
    QPushButton* m_removeButton = nullptr;
};

#endif // LIBRARYPANEL_H
