#include "EditorPanel.h"
#include "StarRatingWidget.h"
#include "models/MediaItem.h"
#include "models/Tag.h"
#include "core/Database.h"
#include "core/MetadataService.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QListWidget>
#include <QPushButton>
#include <QGroupBox>

EditorPanel::EditorPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void EditorPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setSpacing(8);
    
    // Basic info group
    QGroupBox* basicGroup = new QGroupBox(tr("Basic Info"));
    QFormLayout* basicLayout = new QFormLayout(basicGroup);
    
    m_titleEdit = new QLineEdit();
    m_titleEdit->setPlaceholderText(tr("Enter title..."));
    basicLayout->addRow(tr("Title:"), m_titleEdit);
    
    m_descriptionEdit = new QTextEdit();
    m_descriptionEdit->setMaximumHeight(80);
    m_descriptionEdit->setPlaceholderText(tr("Enter description..."));
    basicLayout->addRow(tr("Description:"), m_descriptionEdit);
    
    m_ratingWidget = new StarRatingWidget();
    basicLayout->addRow(tr("Rating:"), m_ratingWidget);
    
    layout->addWidget(basicGroup);
    
    // Tags group
    QGroupBox* tagsGroup = new QGroupBox(tr("Tags"));
    QVBoxLayout* tagsLayout = new QVBoxLayout(tagsGroup);
    
    m_tagsList = new QListWidget();
    m_tagsList->setMaximumHeight(100);
    tagsLayout->addWidget(m_tagsList);
    
    QHBoxLayout* tagInputLayout = new QHBoxLayout();
    m_newTagEdit = new QLineEdit();
    m_newTagEdit->setPlaceholderText(tr("New tag..."));
    tagInputLayout->addWidget(m_newTagEdit, 1);
    
    m_addTagButton = new QPushButton("+");
    m_addTagButton->setFixedWidth(30);
    connect(m_addTagButton, &QPushButton::clicked, this, &EditorPanel::onAddTag);
    tagInputLayout->addWidget(m_addTagButton);
    
    m_removeTagButton = new QPushButton("-");
    m_removeTagButton->setFixedWidth(30);
    connect(m_removeTagButton, &QPushButton::clicked, this, &EditorPanel::onRemoveTag);
    tagInputLayout->addWidget(m_removeTagButton);
    
    tagsLayout->addLayout(tagInputLayout);
    
    layout->addWidget(tagsGroup);
    
    // Save button
    m_saveButton = new QPushButton(tr("Save Changes"));
    m_saveButton->setStyleSheet("QPushButton { padding: 8px; font-weight: bold; }");
    connect(m_saveButton, &QPushButton::clicked, this, &EditorPanel::onSave);
    layout->addWidget(m_saveButton);
    
    layout->addStretch();
    
    // Start disabled
    setEnabled(false);
}

void EditorPanel::setMediaItem(std::shared_ptr<MediaItem> item)
{
    if (!item) {
        clear();
        return;
    }
    
    m_currentItem = item;
    
    m_titleEdit->setText(item->title());
    m_descriptionEdit->setText(item->description());
    m_ratingWidget->setRating(item->rating());
    
    loadTags();
    setEnabled(true);
}

void EditorPanel::clear()
{
    m_currentItem = nullptr;
    m_titleEdit->clear();
    m_descriptionEdit->clear();
    m_ratingWidget->setRating(0);
    m_tagsList->clear();
    setEnabled(false);
}

void EditorPanel::setEnabled(bool enabled)
{
    m_titleEdit->setEnabled(enabled);
    m_descriptionEdit->setEnabled(enabled);
    m_ratingWidget->setEnabled(enabled);
    m_tagsList->setEnabled(enabled);
    m_newTagEdit->setEnabled(enabled);
    m_addTagButton->setEnabled(enabled);
    m_removeTagButton->setEnabled(enabled);
    m_saveButton->setEnabled(enabled);
}

void EditorPanel::loadTags()
{
    m_tagsList->clear();
    
    if (!m_currentItem) return;
    
    auto tags = Database::instance().getTagsForMedia(m_currentItem->id());
    for (const auto& tag : tags) {
        m_tagsList->addItem(tag->name());
    }
}

void EditorPanel::onSave()
{
    if (!m_currentItem) return;
    
    QString title = m_titleEdit->text().trimmed();
    QString description = m_descriptionEdit->toPlainText().trimmed();
    int rating = m_ratingWidget->rating();
    
    // Update database
    Database::instance().updateMediaItem(
        m_currentItem->id(),
        title,
        description,
        rating
    );
    
    // Update local model
    m_currentItem->setTitle(title);
    m_currentItem->setDescription(description);
    m_currentItem->setRating(rating);
    
    // Write to file metadata (optional)
    // MetadataService::instance().writeTitle(m_currentItem->path(), title);
    // MetadataService::instance().writeDescription(m_currentItem->path(), description);
    // MetadataService::instance().writeRating(m_currentItem->path(), rating);
    
    emit metadataChanged(m_currentItem->id());
}

void EditorPanel::onAddTag()
{
    if (!m_currentItem) return;
    
    QString tagName = m_newTagEdit->text().trimmed();
    if (tagName.isEmpty()) return;
    
    // Get or create tag
    auto existingTag = Database::instance().getTagByName(tagName);
    qint64 tagId;
    
    if (existingTag) {
        tagId = existingTag->id();
    } else {
        tagId = Database::instance().insertTag(tagName);
    }
    
    // Add to media
    Database::instance().addTagToMedia(m_currentItem->id(), tagId);
    
    // Update UI
    m_tagsList->addItem(tagName);
    m_newTagEdit->clear();
}

void EditorPanel::onRemoveTag()
{
    if (!m_currentItem) return;
    
    QListWidgetItem* item = m_tagsList->currentItem();
    if (!item) return;
    
    QString tagName = item->text();
    auto tag = Database::instance().getTagByName(tagName);
    
    if (tag) {
        Database::instance().removeTagFromMedia(m_currentItem->id(), tag->id());
    }
    
    delete m_tagsList->takeItem(m_tagsList->row(item));
}
