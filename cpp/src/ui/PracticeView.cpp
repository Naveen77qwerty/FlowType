#include "ui/PracticeView.h"
#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include "ui/LiveTypingWidget.h"
#include "application/KeyboardLayout.h"
#include "ui/KeyboardPanel.h"
#include "ui/KeyboardWidget.h"

#include <QComboBox>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QShowEvent>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QProgressBar>
#include <QFrame>
#include <QMessageBox>
#include <QSignalBlocker>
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
    // Three columns, like the lesson screen: the stats on the left, the passage and keyboard in the middle, and
    // the filters, drills, summary and history on the right.
    auto *rootLayout = theme::makeCenteredColumn(this, theme::metrics::wideColumnWidth);

    auto *topBar = new QHBoxLayout();
    topBar->setSpacing(theme::metrics::headerSpacing);
    backButton_ = new typewriter::TypewriterButton(QStringLiteral("Back"), this);
    backButton_->setObjectName(QStringLiteral("practiceBackButton"));
    auto *heading = new typewriter::TypewriterLabel(QStringLiteral("Practice"), this);
    theme::setTextRole(heading, theme::TextRole::Heading);

    topBar->addWidget(backButton_);
    topBar->addWidget(heading);
    topBar->addStretch();
    // The prompt actions sit in the header, where there is room; the filter row below holds only the filters.

    auto *progressLine = new QProgressBar(this);
    progressLine->setObjectName(QStringLiteral("practiceProgressLine"));
    progressLine->setTextVisible(false);
    progressLine->setFixedHeight(4);
    progressLine->setRange(0, 100);
    progressLine->setStyleSheet(theme::progressLineStyleSheet());

    auto *filterBar = new QVBoxLayout();
    auto *categoryLabel = new typewriter::TypewriterLabel(QStringLiteral("Category:"), this);
    filterBar->addWidget(categoryLabel);
    categoryCombo_ = new QComboBox(this);
    categoryCombo_->addItem(QStringLiteral("All"), QString());
    if (contentRepository_) {
        for (const auto &cat : contentRepository_->categories()) {
            const QString qCat = QString::fromStdString(cat);
            categoryCombo_->addItem(qCat, qCat);
        }
    }
    filterBar->addWidget(categoryCombo_);

    auto *difficultyLabel = new typewriter::TypewriterLabel(QStringLiteral("Difficulty:"), this);
    filterBar->addWidget(difficultyLabel);
    difficultyCombo_ = new QComboBox(this);
    difficultyCombo_->addItem(QStringLiteral("All"), -1);
    difficultyCombo_->addItem(QStringLiteral("Easy"), static_cast<int>(domain::PracticeDifficulty::Easy));
    difficultyCombo_->addItem(QStringLiteral("Medium"), static_cast<int>(domain::PracticeDifficulty::Medium));
    difficultyCombo_->addItem(QStringLiteral("Hard"), static_cast<int>(domain::PracticeDifficulty::Hard));
    filterBar->addWidget(difficultyCombo_);

    adaptiveToggleButton_ = new typewriter::TypewriterButton(QStringLiteral("Show personalized practice"), this);
    adaptiveToggleButton_->setCheckable(true);

    restartButton_ = new typewriter::TypewriterButton(QStringLiteral("Restart"), this);
    newPromptButton_ = new typewriter::TypewriterButton(QStringLiteral("New prompt"), this);
    topBar->addWidget(restartButton_);
    topBar->addWidget(newPromptButton_);

    promptMetaLabel_ = new QLabel(this);
    promptMetaLabel_->setWordWrap(true);
    auto *promptInfoBar = new QVBoxLayout();
    promptInfoBar->addWidget(promptMetaLabel_);
    promptInfoBar->addWidget(adaptiveToggleButton_);

    adaptiveDrillBox_ = new QGroupBox(QStringLiteral("Personalized practice"), this);
    adaptiveDrillBox_->setStyleSheet(theme::compactGroupBoxStyleSheet());
    adaptiveDrillBox_->setVisible(false);
    auto *adaptiveLayout = new QVBoxLayout(adaptiveDrillBox_);
    adaptiveDrillLabel_ = new QLabel(
        QStringLiteral("Use saved typing results to find a short focused drill."), adaptiveDrillBox_);
    adaptiveDrillLabel_->setObjectName(QStringLiteral("adaptiveDrillLabel"));
    adaptiveDrillLabel_->setWordWrap(true);
    adaptiveRecommendButton_ = new QPushButton(QStringLiteral("Find a drill"), adaptiveDrillBox_);
    adaptiveRecommendButton_->setObjectName(QStringLiteral("adaptiveRecommendButton"));
    adaptiveStartButton_ = new QPushButton(QStringLiteral("Start drill"), adaptiveDrillBox_);
    adaptiveStartButton_->setObjectName(QStringLiteral("adaptiveStartButton"));
    theme::setPrimary(adaptiveStartButton_);
    adaptiveDismissButton_ = new QPushButton(QStringLiteral("Dismiss"), adaptiveDrillBox_);
    adaptiveDismissButton_->setObjectName(QStringLiteral("adaptiveDismissButton"));
    adaptiveStartButton_->setVisible(false);
    adaptiveDismissButton_->setVisible(false);
    adaptiveLayout->addWidget(adaptiveDrillLabel_);
    adaptiveLayout->addWidget(adaptiveRecommendButton_);
    adaptiveLayout->addWidget(adaptiveStartButton_);
    adaptiveLayout->addWidget(adaptiveDismissButton_);

    auto *metricsBar = new QVBoxLayout();
    metricsBar->setSpacing(10);
    wpmLabel_ = new QLabel(this);
    accuracyLabel_ = new QLabel(this);
    errorsLabel_ = new QLabel(this);
    timeLabel_ = new QLabel(this);


    std::vector<typewriter::Typewritable *> metricCaptions;
    const auto addMetricCard = [this, metricsBar, &metricCaptions](QLabel *label, const QString& name) {
        auto *card = new QFrame(this);
        card->setObjectName(QStringLiteral("practiceMetricCard"));
        card->setFrameShape(QFrame::StyledPanel);
        card->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QFrame#practiceMetricCard"), 8, theme::metrics::smallRadius));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(8, 4, 8, 4);
        auto *caption = new typewriter::TypewriterLabel(name, card);
        metricCaptions.push_back(caption);
        // Captions use the normal text colour: palette(mid) is a border grey and fails contrast.
        caption->setStyleSheet(QStringLiteral("border: none; padding: 0; background: transparent;"));
        caption->setAlignment(Qt::AlignCenter);
        label->setAlignment(Qt::AlignCenter);
        label->setAccessibleName(name);
        theme::setTextRole(label, theme::TextRole::Subheading);
        cardLayout->addWidget(caption);
        cardLayout->addWidget(label);
        metricsBar->addWidget(card);
    };
    addMetricCard(wpmLabel_, QStringLiteral("Speed"));
    addMetricCard(accuracyLabel_, QStringLiteral("Accuracy"));
    addMetricCard(errorsLabel_, QStringLiteral("Errors"));
    addMetricCard(timeLabel_, QStringLiteral("Time"));

    typingWidget_ = new LiveTypingWidget(this);
    keyboardPanel_ = new KeyboardPanel(this);
    keyboardWidget_ = keyboardPanel_->keyboard();
    keyboardGuidanceLabel_ = new QLabel(this);
    keyboardGuidanceLabel_->setObjectName(QStringLiteral("practiceKeyboardGuidance"));
    keyboardGuidanceLabel_->setAlignment(Qt::AlignCenter);
    keyboardGuidanceLabel_->setWordWrap(true);

    summaryBox_ = new QGroupBox(QStringLiteral("Attempt Summary"), this);
    summaryBox_->setStyleSheet(theme::groupBoxStyleSheet());
    auto *summaryLayout = new QVBoxLayout(summaryBox_);
    summaryLabel_ = new QLabel(summaryBox_);
    summaryLabel_->setWordWrap(true);

    auto *summaryButtons = new QHBoxLayout();
    summaryRetryButton_ = new QPushButton(QStringLiteral("Retry prompt"), summaryBox_);
    theme::setPrimary(summaryRetryButton_);
    summaryRetryButton_->setObjectName(QStringLiteral("summaryRetryButton"));
    summaryNewPromptButton_ = new QPushButton(QStringLiteral("New prompt"), summaryBox_);
    summaryNewPromptButton_->setObjectName(QStringLiteral("summaryNewPromptButton"));
    summaryButtons->addWidget(summaryRetryButton_);
    summaryButtons->addWidget(summaryNewPromptButton_);
    summaryButtons->addStretch();

    summaryLayout->addWidget(summaryLabel_);
    summaryLayout->addLayout(summaryButtons);
    summaryBox_->setVisible(false);

    auto *historyBar = new QVBoxLayout();
    historyLabel_ = new QLabel(this);
    historyLabel_->setWordWrap(true);
    clearHistoryButton_ = new typewriter::TypewriterButton(QStringLiteral("Clear history"), this);
    clearHistoryButton_->setVisible(progressService_ != nullptr);
    historyLabel_->setVisible(progressService_ != nullptr);
    historyBar->addWidget(historyLabel_);
    historyBar->addWidget(clearHistoryButton_);

    metricsTimer_ = new QTimer(this);
    metricsTimer_->setInterval(100);

    auto *leftSide = new QVBoxLayout();
    leftSide->addLayout(metricsBar);
    leftSide->addStretch(1);

    auto *center = new QVBoxLayout();
    center->addWidget(typingWidget_, 1);
    center->addWidget(keyboardPanel_, 0, Qt::AlignHCenter);
    center->addWidget(keyboardGuidanceLabel_);

    auto *rightSide = new QVBoxLayout();
    rightSide->addLayout(filterBar);
    rightSide->addLayout(promptInfoBar);
    rightSide->addWidget(adaptiveDrillBox_);
    rightSide->addWidget(summaryBox_);
    rightSide->addLayout(historyBar);
    rightSide->addStretch(1);

    auto *body = new QHBoxLayout();
    body->setSpacing(theme::metrics::spacing * 2);
    body->addLayout(leftSide, 3);
    body->addLayout(center, 10);
    body->addLayout(rightSide, 3);

    rootLayout->addLayout(topBar);
    rootLayout->addWidget(progressLine);
    rootLayout->addLayout(body, 1);

    connect(backButton_, &QPushButton::clicked, this, &PracticeView::requestBack);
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
    connect(categoryCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::onCategoryChanged);
    connect(difficultyCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::onDifficultyChanged);
    connect(adaptiveToggleButton_, &QPushButton::toggled, this, [this](bool expanded) {
        adaptiveDrillBox_->setVisible(expanded);
        adaptiveToggleButton_->setText(expanded ? QStringLiteral("Hide personalized practice")
                                                : QStringLiteral("Show personalized practice"));
    });

    connect(keyboardPanel_, &KeyboardPanel::layoutChosen, this, &PracticeView::layoutChosen);
    connect(keyboardPanel_, &KeyboardPanel::settingsRequested, this, [this]() {
        // Time spent in settings must not count against the passage.
        const bool wasPaused = typingWidget_->isPaused();
        typingWidget_->setPaused(true);
        pausedForSettings_ = !wasPaused && typingWidget_->isPaused();
        emit settingsRequested();
    });
    connect(typingWidget_, &LiveTypingWidget::attemptUpdated, this, &PracticeView::onAttemptUpdated);
    connect(typingWidget_, &LiveTypingWidget::attemptUpdated, this, [this, progressLine]() {
        const auto& attempt = typingWidget_->attempt();
        const int value = attempt && attempt->promptLength() > 0
            ? static_cast<int>(100 * attempt->typedLength() / attempt->promptLength()) : 0;
        progressLine->setValue(value);
        const char32_t expected = typingWidget_->currentExpected();
        keyboardWidget_->setTarget(expected);
        if (expected == 0) {
            keyboardGuidanceLabel_->setText(QStringLiteral("Practice passage"));
        } else {
            const auto& layout = application::KeyboardLayout::current();
            const auto* key = layout.find(expected);
            const QString keyName = key ? QString::fromUtf8(key->label) : QString::fromUcs4(&expected, 1);
            keyboardGuidanceLabel_->setText(QStringLiteral("Next: %1 · %2")
                .arg(keyName, QString::fromStdString(layout.fingerLabel(expected))));
        }
    });
    connect(typingWidget_, &LiveTypingWidget::keyJudged, this,
            [this](char32_t typed, char32_t, bool correct) {
                correct ? keyboardWidget_->flashPressed(typed) : keyboardWidget_->flashWrong(typed);
            });
    connect(typingWidget_, &LiveTypingWidget::attemptCompleted, this, &PracticeView::onAttemptCompleted);
    connect(metricsTimer_, &QTimer::timeout, this, &PracticeView::refreshLiveMetrics);

    QWidget::setTabOrder(backButton_, restartButton_);
    QWidget::setTabOrder(restartButton_, newPromptButton_);
    QWidget::setTabOrder(newPromptButton_, categoryCombo_);
    QWidget::setTabOrder(categoryCombo_, difficultyCombo_);
    // Every time the page appears: the header, then the filters, then the metric captions, then the history button.
    using typewriter::typed;
    typewriter::animateOnShow(this, {{typed(backButton_), heading, typed(restartButton_), typed(newPromptButton_)},
                                     {categoryLabel, difficultyLabel, typed(adaptiveToggleButton_)},
                                     metricCaptions,
                                     {typed(clearHistoryButton_)}});

    QWidget::setTabOrder(difficultyCombo_, adaptiveToggleButton_);
    QWidget::setTabOrder(adaptiveToggleButton_, adaptiveRecommendButton_);
    QWidget::setTabOrder(adaptiveRecommendButton_, adaptiveStartButton_);
    QWidget::setTabOrder(adaptiveStartButton_, adaptiveDismissButton_);
    QWidget::setTabOrder(adaptiveDismissButton_, typingWidget_);
    QWidget::setTabOrder(typingWidget_, summaryRetryButton_);
    QWidget::setTabOrder(summaryRetryButton_, summaryNewPromptButton_);
    QWidget::setTabOrder(summaryNewPromptButton_, clearHistoryButton_);

    refreshHistorySummary();
    loadNextPrompt();
}

void PracticeView::requestBack() {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("leave practice"))) {
        return;
    }
    metricsTimer_->stop();
    emit backRequested();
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
    if (!confirmDiscardCurrentAttempt(QStringLiteral("start a new prompt"))) {
        return;
    }
    loadPrompt();
}

void PracticeView::loadPrompt() {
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

void PracticeView::onCategoryChanged(int index) {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("change the category"))) {
        const QSignalBlocker blocker(categoryCombo_);
        categoryCombo_->setCurrentIndex(previousCategoryIndex_);
        return;
    }
    previousCategoryIndex_ = index;
    loadPrompt();
}

void PracticeView::onDifficultyChanged(int index) {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("change the difficulty"))) {
        const QSignalBlocker blocker(difficultyCombo_);
        difficultyCombo_->setCurrentIndex(previousDifficultyIndex_);
        return;
    }
    previousDifficultyIndex_ = index;
    loadPrompt();
}

bool PracticeView::confirmDiscardCurrentAttempt(const QString &action) {
    const auto &attempt = typingWidget_->attempt();
    if (!attempt || attempt->state() == domain::AttemptState::NotStarted || attempt->isComplete()) {
        return true;
    }
    return QMessageBox::question(
               this, QStringLiteral("Discard this attempt?"),
               QStringLiteral("If you %1, your current typing progress will be lost and won't be saved.")
                   .arg(action),
               QMessageBox::Discard | QMessageBox::Cancel,
               QMessageBox::Cancel) == QMessageBox::Discard;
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
    // Replacing the passage throws away typing in progress, so ask first, as Restart and New prompt do. Cancelling
    // leaves the drill offered.
    if (!confirmDiscardCurrentAttempt(QStringLiteral("start the drill"))) {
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
    if (!confirmDiscardCurrentAttempt(QStringLiteral("restart"))) {
        return;
    }
    metricsTimer_->stop();
    summaryBox_->setVisible(false);
    summaryLabel_->clear();
    typingWidget_->restart();
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void PracticeView::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    keyboardPanel_->setVisible(height() >= theme::metrics::practiceKeyboardMinViewHeight &&
                               width() >= theme::metrics::keyboardMinViewWidth);
}

void PracticeView::hideEvent(QHideEvent *event) {
    metricsTimer_->stop();
    QWidget::hideEvent(event);
}

void PracticeView::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (pausedForSettings_) {  // back from the keyboard settings: carry on with the passage
        pausedForSettings_ = false;
        typingWidget_->setPaused(false);
        typingWidget_->setFocus(Qt::OtherFocusReason);
    }
}

void PracticeView::refreshForLayout() {
    keyboardPanel_->refreshLayout();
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
    // The passage is finished, so the next step is a summary button: Enter retries, Tab reaches New prompt.
    summaryRetryButton_->setFocus(Qt::OtherFocusReason);
    if (auto *scroll = findChild<QScrollArea *>(QStringLiteral("pageScrollArea"))) {
        QTimer::singleShot(0, scroll, [scroll, box = summaryBox_]() { scroll->ensureWidgetVisible(box); });
    }

    if (progressService_ && typingWidget_->attempt().has_value()) {
        const auto result = domain::ScoreCalculator::toTestResult(
            *typingWidget_->attempt(),
            domain::SessionMode::Practice,
            currentPromptId_);
        const auto saveRes = progressService_->recordResult(result, typingWidget_->attempt()->observations());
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
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Clear practice history?"),
        QStringLiteral("This will permanently remove all saved practice attempts."),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) {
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
    wpmLabel_->setText(QStringLiteral("%1 WPM").arg(QString::number(metrics.wpm, 'f', 1)));
    accuracyLabel_->setText(QStringLiteral("%1%").arg(QString::number(metrics.accuracy, 'f', 1)));
    errorsLabel_->setText(QString::number(metrics.incorrectCharacters));
    timeLabel_->setText(QStringLiteral("%1s").arg(QString::number(metrics.durationSeconds, 'f', 1)));
}

void PracticeView::refreshForUser() {
    dismissAdaptiveDrill();
    refreshHistorySummary();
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
