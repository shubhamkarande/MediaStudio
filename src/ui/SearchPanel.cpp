#include "SearchPanel.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QDateEdit>
#include <QGroupBox>
#include <QTimer>

SearchPanel::SearchPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void SearchPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    
    // Search box
    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText(tr("Search files..."));
    m_searchEdit->setClearButtonEnabled(true);
    
    // Debounced search
    QTimer* searchTimer = new QTimer(this);
    searchTimer->setSingleShot(true);
    searchTimer->setInterval(300);
    
    connect(m_searchEdit, &QLineEdit::textChanged, [searchTimer]() {
        searchTimer->start();
    });
    connect(searchTimer, &QTimer::timeout, [this]() {
        emit searchTextChanged(m_searchEdit->text());
    });
    
    layout->addWidget(m_searchEdit);
    
    // Filters group
    QGroupBox* filtersGroup = new QGroupBox(tr("Filters"));
    QFormLayout* filtersLayout = new QFormLayout(filtersGroup);
    
    // Type filter
    m_typeCombo = new QComboBox();
    m_typeCombo->addItem(tr("All Media"), "");
    m_typeCombo->addItem(tr("Images Only"), "image");
    m_typeCombo->addItem(tr("Videos Only"), "video");
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SearchPanel::filtersChanged);
    filtersLayout->addRow(tr("Type:"), m_typeCombo);
    
    // Rating filter
    QWidget* ratingWidget = new QWidget();
    QHBoxLayout* ratingLayout = new QHBoxLayout(ratingWidget);
    ratingLayout->setContentsMargins(0, 0, 0, 0);
    
    m_ratingSlider = new QSlider(Qt::Horizontal);
    m_ratingSlider->setRange(0, 5);
    m_ratingSlider->setValue(0);
    connect(m_ratingSlider, &QSlider::valueChanged, this, &SearchPanel::onRatingChanged);
    ratingLayout->addWidget(m_ratingSlider, 1);
    
    m_ratingLabel = new QLabel(tr("Any"));
    m_ratingLabel->setMinimumWidth(40);
    ratingLayout->addWidget(m_ratingLabel);
    
    filtersLayout->addRow(tr("Min Rating:"), ratingWidget);
    
    layout->addWidget(filtersGroup);
    layout->addStretch();
}

QString SearchPanel::searchText() const
{
    return m_searchEdit->text();
}

QString SearchPanel::typeFilter() const
{
    return m_typeCombo->currentData().toString();
}

int SearchPanel::ratingFilter() const
{
    return m_ratingSlider->value();
}

void SearchPanel::onRatingChanged(int value)
{
    if (value == 0) {
        m_ratingLabel->setText(tr("Any"));
    } else {
        QString stars;
        for (int i = 0; i < value; ++i) {
            stars += "★";
        }
        m_ratingLabel->setText(stars);
    }
    emit filtersChanged();
}
