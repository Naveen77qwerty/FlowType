#include "ui/PracticeView.h"

#include "ui/LiveTypingWidget.h"

#include <QComboBox>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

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
    std::shared_ptr<application::ProgressService> progressService,
    std::shared_ptr<const application::LessonRepository> lessonRepository,
    QWidget *parent)
    : QWidget(parent),
      contentRepository_(std::move(contentRepository)),
      progressService_(std::move(progressService)),
      lessonRepository_(std::move(lessonRepository)),
      adaptiveGenerator_(std::make_unique<application::AdaptivePracticeGenerator>(
          contentRepository_)) {
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(14);

    auto *topBar = new QHBoxLayout();
    backButton_ = new QPushButton(QStringLiteral("Back"), this);
    backButton_->setObjectName(QStringLiteral("practiceBackButton"));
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

    adaptiveDrillBox_ = new QGroupBox(QStringLiteral("Personalized practice"), this);
    auto *adaptiveLayout = new QHBoxLayout(adaptiveDrillBox_);
    adaptiveDrillLabel_ = new QLabel(
        QStringLiteral("Use saved typing results to find a short focused drill."), adaptiveDrillBox_);
    adaptiveDrillLabel_->setObjectName(QStringLiteral("adaptiveDrillLabel"));
    adaptiveDrillLabel_->setWordWrap(true);
    adaptiveRecommendButton_ = new QPushButton(QStringLiteral("Find a drill"), adaptiveDrillBox_);
    adaptiveRecommendButton_->setObjectName(QStringLiteral("adaptiveRecommendButton"));
    adaptiveStartButton_ = new QPushButton(QStringLiteral("Start drill"), adaptiveDrillBox_);
    adaptiveStartButton_->setObjectName(QStringLiteral("adaptiveStartButton"));
    adaptiveDismissButton_ = new QPushButton(QStringLiteral("Dismiss"), adaptiveDrillBox_);
    adaptiveDismissButton_->setObjectName(QStringLiteral("adaptiveDismissButton"));
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(false);
    adaptiveLayout->addWidget(adaptiveDrillLabel_, 1);
    adaptiveLayout->addWidget(adaptiveRecommendButton_);
    adaptiveLayout->addWidget(adaptiveStartButton_);
    adaptiveLayout->addWidget(adaptiveDismissButton_);

    auto *metricsBar = new QHBoxLayout();
    metricsBar->setSpacing(20);
    wpmLabel_ = new QLabel(this);
    accuracyLabel_ = new QLabel(this);
    errorsLabel_ = new QLabel(this);
    timeLabel_ = new QLabel(this);

    QFont metricFont = wpmLabel_->font();
    metricFont.setBold(true);
    wpmLabel_->setFont(metricFont);
    accuracyLabel_->setFont(metricFont);
    errorsLabel_->setFont(metricFont);
    timeLabel_->setFont(metricFont);

    metricsBar->addWidget(wpmLabel_);
    metricsBar->addWidget(accuracyLabel_);
    metricsBar->addWidget(errorsLabel_);
    metricsBar->addWidget(timeLabel_);
    metricsBar->addStretch();

    typingWidget_ = new LiveTypingWidget(this);

    summaryBox_ = new QGroupBox(QStringLiteral("Attempt Summary"), this);
    auto *summaryLayout = new QVBoxLayout(summaryBox_);
    summaryLabel_ = new QLabel(summaryBox_);
    summaryLabel_->setWordWrap(true);

    auto *summaryButtons = new QHBoxLayout();
    summaryRetryButton_ = new QPushButton(QStringLiteral("Retry Prompt"), summaryBox_);
    summaryRetryButton_->setObjectName(QStringLiteral("summaryRetryButton"));
    summaryNewPromptButton_ = new QPushButton(QStringLiteral("New Prompt"), summaryBox_);
    summaryNewPromptButton_->setObjectName(QStringLiteral("summaryNewPromptButton"));
    summaryButtons->addWidget(summaryRetryButton_);
    summaryButtons->addWidget(summaryNewPromptButton_);
    summaryButtons->addStretch();

    summaryLayout->addWidget(summaryLabel_);
    summaryLayout->addLayout(summaryButtons);
    summaryBox_->setVisible(false);

    auto *historyBar = new QHBoxLayout();
    historyLabel_ = new QLabel(this);
    historyLabel_->setWordWrap(true);
    clearHistoryButton_ = new QPushButton(QStringLiteral("Clear History"), this);
    clearHistoryButton_->setVisible(progressService_ != nullptr);
    historyLabel_->setVisible(progressService_ != nullptr);
    historyBar->addWidget(historyLabel_, 1);
    historyBar->addWidget(clearHistoryButton_);

    metricsTimer_ = new QTimer(this);
    metricsTimer_->setInterval(100);

    rootLayout->addLayout(topBar);
    rootLayout->addLayout(filterBar);
    rootLayout->addWidget(promptMetaLabel_);
    rootLayout->addWidget(adaptiveDrillBox_);
    rootLayout->addLayout(metricsBar);
    rootLayout->addWidget(typingWidget_, 1);
    rootLayout->addWidget(summaryBox_);
    rootLayout->addLayout(historyBar);

    connect(backButton_, &QPushButton::clicked, this, [this]() {
        metricsTimer_->stop();
        emit backRequested();
    });
    connect(newPromptButton_, &QPushButton::clicked, this, &PracticeView::loadNextPrompt);
    connect(adaptiveRecommendButton_, &QPushButton::clicked,
            this, &PracticeView::recommendAdaptiveDrill);
    connect(adaptiveStartButton_, &QPushButton::clicked,
            this, &PracticeView::startAdaptiveDrill);
    connect(adaptiveDismissButton_, &QPushButton::clicked,
            this, &PracticeView::dismissAdaptiveDrill);
    connect(restartButton_, &QPushButton::clicked, this, &PracticeView::restartPrompt);
    connect(summaryRetryButton_, &QPushButton::clicked, this, &PracticeView::restartPrompt);
    connect(summaryNewPromptButton_, &QPushButton::clicked, this, &PracticeView::loadNextPrompt);
    connect(clearHistoryButton_, &QPushButton::clicked, this, &PracticeView::onClearHistoryClicked);
    connect(categoryCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::loadNextPrompt);
    connect(difficultyCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::loadNextPrompt);

    connect(typingWidget_, &LiveTypingWidget::attemptUpdated, this, &PracticeView::onAttemptUpdated);
    connect(typingWidget_, &LiveTypingWidget::attemptCompleted, this, &PracticeView::onAttemptCompleted);
    connect(metricsTimer_, &QTimer::timeout, this, &PracticeView::refreshLiveMetrics);

    QWidget::setTabOrder(backButton_, categoryCombo_);
    QWidget::setTabOrder(categoryCombo_, difficultyCombo_);
    QWidget::setTabOrder(difficultyCombo_, restartButton_);
    QWidget::setTabOrder(restartButton_, newPromptButton_);
    QWidget::setTabOrder(newPromptButton_, adaptiveRecommendButton_);
    QWidget::setTabOrder(adaptiveRecommendButton_, adaptiveStartButton_);
    QWidget::setTabOrder(adaptiveStartButton_, adaptiveDismissButton_);
    QWidget::setTabOrder(adaptiveDismissButton_, typingWidget_);
    QWidget::setTabOrder(typingWidget_, summaryRetryButton_);
    QWidget::setTabOrder(summaryRetryButton_, summaryNewPromptButton_);
    QWidget::setTabOrder(summaryNewPromptButton_, clearHistoryButton_);

    refreshHistorySummary();
    loadNextPrompt();
}

void PracticeView::focusTypingArea() {
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

bool PracticeView::isSummaryVisible() const {
    return summaryBox_->isVisible();
}

QString PracticeView::wpmText() const {
    return wpmLabel_->text();
}

QString PracticeView::accuracyText() const {
    return accuracyLabel_->text();
}

QString PracticeView::errorsText() const {
    return errorsLabel_->text();
}

QString PracticeView::timeText() const {
    return timeLabel_->text();
}

QString PracticeView::summaryText() const {
    return summaryLabel_->text();
}

QString PracticeView::historyText() const {
    return historyLabel_->text();
}

QString PracticeView::adaptiveDrillText() const {
    return adaptiveDrillLabel_->text();
}

bool PracticeView::isAdaptiveDrillVisible() const {
    return pendingAdaptiveDrill_.has_value();
}

void PracticeView::loadNextPrompt() {
    metricsTimer_->stop();
    pendingAdaptiveDrill_.reset();
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(false);
    adaptiveDrillLabel_->setText(
        QStringLiteral("Use saved typing results to find a short focused drill."));
    summaryBox_->setVisible(false);
    summaryLabel_->clear();

    if (!contentRepository_) {
        currentPromptId_.clear();
        promptMetaLabel_->setText(QStringLiteral("No practice content repository configured."));
        typingWidget_->setPrompt(QString());
        lastMetrics_ = {};
        applyMetricsToLabels(lastMetrics_);
        return;
    }

    const auto prompt = contentRepository_->nextPrompt(currentFilter());
    if (!prompt.has_value()) {
        currentPromptId_.clear();
        promptMetaLabel_->setText(
            QStringLiteral("No prompts match the selected category and difficulty."));
        typingWidget_->setPrompt(QString());
        lastMetrics_ = {};
        applyMetricsToLabels(lastMetrics_);
        return;
    }

    currentPromptId_ = prompt->id;
    promptMetaLabel_->setText(
        QStringLiteral("Category: %1  |  Difficulty: %2")
            .arg(QString::fromStdString(prompt->category), difficultyLabel(prompt->difficulty)));
    typingWidget_->setPrompt(QString::fromStdString(prompt->text));
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::recommendAdaptiveDrill() {
    pendingAdaptiveDrill_.reset();
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(true);
    if (!adaptiveGenerator_) {
        adaptiveDrillLabel_->setText(QStringLiteral("No practice content is available."));
        return;
    }

    const domain::UserProfile emptyProfile;
    const domain::UserProfile& profile = progressService_
                                             ? progressService_->profile()
                                             : emptyProfile;
    std::vector<std::string> learnedKeys;
    if (lessonRepository_) {
        for (const domain::Lesson& lesson : lessonRepository_->lessons()) {
            if (!profile.hasCompletedLesson(lesson.id)) {
                continue;
            }
            for (const std::string& key : lesson.targetKeys) {
                if (std::find(learnedKeys.begin(), learnedKeys.end(), key) == learnedKeys.end()) {
                    learnedKeys.push_back(key);
                }
            }
        }
    }

    pendingAdaptiveDrill_ = adaptiveGenerator_->recommend(profile, learnedKeys);
    if (!pendingAdaptiveDrill_) {
        adaptiveDrillLabel_->setText(
            QStringLiteral("No short curated prompt currently covers these weak keys. Keep using regular practice."));
        return;
    }

    const application::AdaptiveDrill& drill = *pendingAdaptiveDrill_;
    adaptiveDrillLabel_->setText(
        QStringLiteral("%1\n\nPreview: %2")
            .arg(QString::fromStdString(drill.explanation),
                 QString::fromStdString(drill.prompt.text)));
    adaptiveStartButton_->setText(drill.personalized
                                      ? QStringLiteral("Start focused drill")
                                      : QStringLiteral("Start regular prompt"));
    adaptiveStartButton_->setVisible(true);
}

void PracticeView::startAdaptiveDrill() {
    if (!pendingAdaptiveDrill_) {
        return;
    }
    const application::AdaptiveDrill drill = *pendingAdaptiveDrill_;
    pendingAdaptiveDrill_.reset();
    currentPromptId_ = drill.personalized
                           ? "adaptive:" + drill.prompt.id
                           : drill.prompt.id;
    metricsTimer_->stop();
    summaryBox_->setVisible(false);
    summaryLabel_->clear();
    promptMetaLabel_->setText(
        QStringLiteral("%1 · %2")
            .arg(drill.personalized ? QStringLiteral("Focused practice")
                                    : QStringLiteral("Regular practice"),
                 QString::fromStdString(drill.prompt.category)));
    typingWidget_->setPrompt(QString::fromStdString(drill.prompt.text));
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(false);
    adaptiveDrillLabel_->setText(QStringLiteral("Drill started. Its result will join your saved practice history."));
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::dismissAdaptiveDrill() {
    pendingAdaptiveDrill_.reset();
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(false);
    adaptiveDrillLabel_->setText(QStringLiteral("Drill dismissed. Your current prompt is unchanged."));
}

void PracticeView::restartPrompt() {
    metricsTimer_->stop();
    summaryBox_->setVisible(false);
    summaryLabel_->clear();
    typingWidget_->restart();
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::hideEvent(QHideEvent *event) {
    metricsTimer_->stop();
    QWidget::hideEvent(event);
}

void PracticeView::onAttemptUpdated() {
    refreshLiveMetrics();

    const auto &attempt = typingWidget_->attempt();
    if (attempt.has_value() && attempt->state() == domain::AttemptState::InProgress) {
        if (!metricsTimer_->isActive()) {
            metricsTimer_->start();
        }
    } else {
        metricsTimer_->stop();
    }
}

void PracticeView::onAttemptCompleted() {
    metricsTimer_->stop();
    refreshLiveMetrics();

    summaryLabel_->setText(
        QStringLiteral("WPM: %1  |  Raw WPM: %2  |  Accuracy: %3%  |  Time: %4s\n"
                       "Characters: %5/%6 correct  |  Current errors: %7  |  "
                       "Total error events: %8 (%9 corrected)")
            .arg(QString::number(lastMetrics_.wpm, 'f', 1))
            .arg(QString::number(lastMetrics_.rawWpm, 'f', 1))
            .arg(QString::number(lastMetrics_.accuracy, 'f', 1))
            .arg(QString::number(lastMetrics_.durationSeconds, 'f', 1))
            .arg(lastMetrics_.correctCharacters)
            .arg(lastMetrics_.promptLength)
            .arg(lastMetrics_.incorrectCharacters)
            .arg(lastMetrics_.errorEvents)
            .arg(lastMetrics_.correctedCharacters));
    summaryBox_->setVisible(true);

    if (progressService_ && typingWidget_->attempt().has_value()) {
        const auto result = domain::ScoreCalculator::toTestResult(
            *typingWidget_->attempt(),
            domain::SessionMode::Practice,
            currentPromptId_);
        const auto saveRes = progressService_->recordResult(result);
        refreshHistorySummary(
            saveRes.ok ? QString() : QString::fromStdString(saveRes.errorMessage));
    }
}

void PracticeView::refreshLiveMetrics() {
    const auto &attempt = typingWidget_->attempt();
    if (!attempt.has_value()) {
        lastMetrics_ = {};
        applyMetricsToLabels(lastMetrics_);
        return;
    }

    lastMetrics_ = domain::ScoreCalculator::evaluate(*attempt);
    applyMetricsToLabels(lastMetrics_);
}

void PracticeView::onClearHistoryClicked() {
    if (!progressService_) {
        return;
    }
    const auto clearRes = progressService_->clearHistory();
    refreshHistorySummary(
        clearRes.ok ? QString() : QString::fromStdString(clearRes.errorMessage));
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

void PracticeView::applyMetricsToLabels(const domain::ScoreMetrics &metrics) {
    wpmLabel_->setText(QStringLiteral("WPM: %1").arg(QString::number(metrics.wpm, 'f', 1)));
    accuracyLabel_->setText(
        QStringLiteral("Accuracy: %1%").arg(QString::number(metrics.accuracy, 'f', 1)));
    errorsLabel_->setText(QStringLiteral("Errors: %1").arg(metrics.incorrectCharacters));
    timeLabel_->setText(
        QStringLiteral("Time: %1s").arg(QString::number(metrics.durationSeconds, 'f', 1)));
}

void PracticeView::refreshHistorySummary(const QString &saveWarning) {
    if (!progressService_) {
        return;
    }
    const auto &profile = progressService_->profile();
    QString text = QStringLiteral("Saved history: %1 attempts  |  Avg WPM: %2  |  Best WPM: %3")
                       .arg(profile.totalAttempts())
                       .arg(QString::number(profile.averageWpm(), 'f', 1))
                       .arg(QString::number(profile.bestWpm(), 'f', 1));
    if (!saveWarning.isEmpty()) {
        text += QStringLiteral("  |  Save warning: %1").arg(saveWarning);
    }
    historyLabel_->setText(text);
    clearHistoryButton_->setEnabled(profile.totalAttempts() > 0);
}

}  // namespace typing::ui
