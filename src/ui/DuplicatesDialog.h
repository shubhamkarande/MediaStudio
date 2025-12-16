#ifndef DUPLICATESDIALOG_H
#define DUPLICATESDIALOG_H

#include <QDialog>
#include <QVector>

class DuplicateFinder;
class QListWidget;
class QPushButton;
class QProgressBar;
class QLabel;

/**
 * @brief Dialog for viewing and managing duplicate files
 */
class DuplicatesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DuplicatesDialog(QWidget* parent = nullptr);
    ~DuplicatesDialog();

private slots:
    void onScanStarted();
    void onScanProgress(int current, int total);
    void onScanFinished(int groupCount, qint64 totalSize);
    void onGroupSelected(int index);
    void onDeleteSelected();

private:
    void setupUI();
    void startScan();
    
    DuplicateFinder* m_finder = nullptr;
    
    QListWidget* m_groupList = nullptr;
    QListWidget* m_itemList = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_scanButton = nullptr;
    QPushButton* m_deleteButton = nullptr;
};

#endif // DUPLICATESDIALOG_H
