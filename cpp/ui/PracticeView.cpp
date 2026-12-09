#include "ui/PracticeView.h"

#include "ui/LiveTypingWidget.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace typing::ui {

namespace {

QString difficultyLabel(domain::PracticeDifficulty difficulty) {
    switch (difficulty) {
        case domain::PracticeDifficulty::Easy:
            return QStringLiteral("Easy");
        case domain::PracticeDifficulty::Medium:
            return QStringLiteral("Medium");
        case domain::PracticeDifficulty::Hard:
            return QStringLiteral("Hard");
    }
    return QStringLiteral("Medium");
}

}  // namespace

PracticeView::PracticeView(
    std::shared_ptr<application::ContentRepository> contentRepository,
    QWidget *parent)
    : QWidget(parent), contentRepository_(std::move(contentRepository)) {
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(14);

    auto *topBar = new QHBoxLayout();
    backButton_ = new QPushButton(QStringLiteral("Back"), this);
    auto *heading = new QLabel(QStringLiteral("Practice Mode"), this);
    QFont headingFont = heading->font();
    headingFont.setPointSize(16);
    headingFont.setBold(true);
    heading->setFont(headingFont);

    topBar->addWidget(backButton_);
    topBar->addSpacing(12);
    topBar->addWidget(heading);
    topBar->addStretch();

    auto *filterBar = new QHBoxLayout();
    filterBar->addWidget(new QLabel(QStringLiteral("Category:"), this));
    categoryCombo_ = new QComboBox(this);
    categoryCombo_->addItem(QStringLiteral("All"), QString());
    if (contentRepository_) {
        for (const auto &cat : contentRepository_->categories()) {
            const QString qCat = QString::fromStdString(cat);
            categoryCombo_->addItem(qCat, qCat);
        }
    }
    filterBar->addWidget(categoryCombo_);

    filterBar->addSpacing(12);
    filterBar->addWidget(new QLabel(QStringLiteral("Difficulty:"), this));
    difficultyCombo_ = new QComboBox(this);
    difficultyCombo_->addItem(QStringLiteral("All"), -1);
    difficultyCombo_->addItem(QStringLiteral("Easy"), static_cast<int>(domain::PracticeDifficulty::Easy));
    difficultyCombo_->addItem(QStringLiteral("Medium"), static_cast<int>(domain::PracticeDifficulty::Medium));
    difficultyCombo_->addItem(QStringLiteral("Hard"), static_cast<int>(domain::PracticeDifficulty::Hard));
    filterBar->addWidget(difficultyCombo_);

    filterBar->addStretch();

    restartButton_ = new QPushButton(QStringLiteral("Restart"), this);
    newPromptButton_ = new QPushButton(QStringLiteral("New Prompt"), this);
    filterBar->addWidget(restartButton_);
    filterBar->addWidget(newPromptButton_);

    promptMetaLabel_ = new QLabel(this);
    typingWidget_ = new LiveTypingWidget(this);

    rootLayout->addLayout(topBar);
    rootLayout->addLayout(filterBar);
    rootLayout->addWidget(promptMetaLabel_);
    rootLayout->addWidget(typingWidget_, 1);

    connect(backButton_, &QPushButton::clicked, this, &PracticeView::backRequested);
    connect(newPromptButton_, &QPushButton::clicked, this, &PracticeView::loadNextPrompt);
    connect(restartButton_, &QPushButton::clicked, this, &PracticeView::restartPrompt);
    connect(categoryCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::loadNextPrompt);
    connect(difficultyCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::loadNextPrompt);

    loadNextPrompt();
}

void PracticeView::focusTypingArea() {
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::loadNextPrompt() {
    if (!contentRepository_) {
        promptMetaLabel_->setText(QStringLiteral("No practice content repository configured."));
        typingWidget_->setPrompt(QString());
        return;
    }

    const auto prompt = contentRepository_->nextPrompt(currentFilter());
    if (!prompt.has_value()) {
        promptMetaLabel_->setText(
            QStringLiteral("No prompts match the selected category and difficulty."));
        typingWidget_->setPrompt(QString());
        return;
    }

    promptMetaLabel_->setText(
        QStringLiteral("Category: %1  |  Difficulty: %2")
            .arg(QString::fromStdString(prompt->category), difficultyLabel(prompt->difficulty)));
    typingWidget_->setPrompt(QString::fromStdString(prompt->text));
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::restartPrompt() {
    typingWidget_->restart();
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

application::PracticeFilter PracticeView::currentFilter() const {
    application::PracticeFilter filter;
    const QString cat = categoryCombo_->currentData().toString();
    if (!cat.isEmpty()) {
        filter.category = cat.toStdString();
    }
    const int diffInt = difficultyCombo_->currentData().toInt();
    if (diffInt >= 0) {
        filter.difficulty = static_cast<domain::PracticeDifficulty>(diffInt);
    }
    return filter;
}

}  // namespace typing::ui
