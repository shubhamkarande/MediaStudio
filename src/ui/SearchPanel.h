#ifndef SEARCHPANEL_H
#define SEARCHPANEL_H

#include <QWidget>

class QLineEdit;
class QComboBox;
class QSlider;
class QLabel;
class QDateEdit;

/**
 * @brief Search and filter panel
 */
class SearchPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SearchPanel(QWidget* parent = nullptr);
    
    QString searchText() const;
    QString typeFilter() const;
    int ratingFilter() const;

signals:
    void searchTextChanged(const QString& text);
    void filtersChanged();

private slots:
    void onRatingChanged(int value);

private:
    void setupUI();
    
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_typeCombo = nullptr;
    QSlider* m_ratingSlider = nullptr;
    QLabel* m_ratingLabel = nullptr;
    QDateEdit* m_fromDate = nullptr;
    QDateEdit* m_toDate = nullptr;
};

#endif // SEARCHPANEL_H
