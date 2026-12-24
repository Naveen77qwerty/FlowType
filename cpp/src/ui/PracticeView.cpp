#include "ui/PracticeView.h"
#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include "ui/LiveTypingWidget.h"
#include "application/KeyboardLayout.h"
#include "application/PracticeCoach.h"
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
#include <QStringList>
#include <QTextDocumentFragment>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

namespace typing::ui {

namespace {

/// "k: missed 2 of 14 (14%), was 54%" without the name, for a card that already starts with it.
QString outcomeWithoutName(const application::FocusInsight &insight, const std::string &outcome) {
    const std::string name = insight.target + ": ";
    return QString::fromStdString(outcome.starts_with(name) ? outcome.substr(name.size()) : outcome);
}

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
    // Three columns, like the lesson screen: the stats on the left, the passage and keyboard in the middle (under why,
    // for a drill), and on the right what to type, the results and the history.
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
    // The passage actions sit in the header, where there is room; the column on the right holds only the choices.

    auto *progressLine = new QProgressBar(this);
    progressLine->setObjectName(QStringLiteral("practiceProgressLine"));
    progressLine->setTextVisible(false);
    progressLine->setFixedHeight(4);
    progressLine->setRange(0, 100);
    progressLine->setStyleSheet(theme::progressLineStyleSheet());

    // What to type: where passages come from, then (for sentences and classic passages) a topic and a level.
    auto *filterBar = new QVBoxLayout();
    auto *sourceLabel = new typewriter::TypewriterLabel(QStringLiteral("Practice:"), this);
    filterBar->addWidget(sourceLabel);
    sourceCombo_ = new QComboBox(this);
    sourceCombo_->setObjectName(QStringLiteral("practiceSourceCombo"));
    sourceCombo_->setAccessibleName(QStringLiteral("What to practise"));
    sourceCombo_->addItem(QStringLiteral("Fresh sentences"), static_cast<int>(Source::Sentences));
    sourceCombo_->addItem(QStringLiteral("Classic passages"), static_cast<int>(Source::Classic));
    sourceCombo_->addItem(QStringLiteral("My weak spots"), static_cast<int>(Source::WeakSpots));
    sourceCombo_->setItemData(0, QStringLiteral("New sentences every time, on the topic and level you choose."),
                              Qt::ToolTipRole);
    sourceCombo_->setItemData(1, QStringLiteral("Hand-written passages."), Qt::ToolTipRole);
    sourceCombo_->setItemData(2, QStringLiteral("A drill on the keys and letter pairs you find hardest, with tips."),
                              Qt::ToolTipRole);
    filterBar->addWidget(sourceCombo_);

    auto *categoryLabel = new typewriter::TypewriterLabel(QStringLiteral("Topic:"), this);
    categoryLabel_ = categoryLabel;
    filterBar->addWidget(categoryLabel);
    categoryCombo_ = new QComboBox(this);
    categoryCombo_->setObjectName(QStringLiteral("practiceCategoryCombo"));
    categoryCombo_->setAccessibleName(QStringLiteral("Topic"));
    filterBar->addWidget(categoryCombo_);

    auto *difficultyLabel = new typewriter::TypewriterLabel(QStringLiteral("Level:"), this);
    difficultyLabel_ = difficultyLabel;
    filterBar->addWidget(difficultyLabel);
    difficultyCombo_ = new QComboBox(this);
    difficultyCombo_->setObjectName(QStringLiteral("practiceDifficultyCombo"));
    difficultyCombo_->setAccessibleName(QStringLiteral("Level"));
    difficultyCombo_->addItem(QStringLiteral("Any"), -1);
    difficultyCombo_->addItem(QStringLiteral("Easy"), static_cast<int>(domain::PracticeDifficulty::Easy));
    difficultyCombo_->addItem(QStringLiteral("Medium"), static_cast<int>(domain::PracticeDifficulty::Medium));
    difficultyCombo_->addItem(QStringLiteral("Hard"), static_cast<int>(domain::PracticeDifficulty::Hard));
    filterBar->addWidget(difficultyCombo_);

    restartButton_ = new typewriter::TypewriterButton(QStringLiteral("Restart"), this);
    newPromptButton_ = new typewriter::TypewriterButton(QStringLiteral("New passage"), this);
    newPromptButton_->setObjectName(QStringLiteral("practiceNewPromptButton"));
    topBar->addWidget(restartButton_);
    topBar->addWidget(newPromptButton_);

    // One quiet line naming the passage: "Fresh sentences · Nature · Medium".
    promptMetaLabel_ = new QLabel(this);
    promptMetaLabel_->setObjectName(QStringLiteral("practicePromptMeta"));
    promptMetaLabel_->setWordWrap(true);
    filterBar->addWidget(promptMetaLabel_);

    // Why this drill: shown only for a weak-spots drill, across the top of the passage. A chip per focus target with
    // the number that made it one ("k · missed 30%"), then what was found and how to work on it for the chosen chip:
    // one target at a time keeps the passage and keyboard in view. Under them one line on how the drill works (or the
    // whole explanation, for a drill from the passages). The header's New drill and Restart do the rest.
    adaptiveDrillBox_ = new QGroupBox(QStringLiteral("Why this drill"), this);
    adaptiveDrillBox_->setObjectName(QStringLiteral("adaptiveDrillBox"));
    adaptiveDrillBox_->setStyleSheet(theme::compactGroupBoxStyleSheet());
    adaptiveDrillBox_->setVisible(false);
    auto *adaptiveLayout = new QVBoxLayout(adaptiveDrillBox_);
    focusChipRow_ = new QHBoxLayout();
    focusChipRow_->setSpacing(theme::metrics::spacing);
    focusChipRow_->addStretch(1);
    adaptiveLayout->addLayout(focusChipRow_);
    focusDetailLabel_ = new QLabel(adaptiveDrillBox_);
    focusDetailLabel_->setObjectName(QStringLiteral("adaptiveFocusDetail"));
    focusDetailLabel_->setWordWrap(true);
    focusDetailLabel_->setTextFormat(Qt::RichText);
    focusDetailLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    focusDetailLabel_->setStyleSheet(
        theme::cardStyleSheet(QStringLiteral("QLabel#adaptiveFocusDetail"), 8, theme::metrics::smallRadius));
    focusDetailLabel_->setVisible(false);
    adaptiveLayout->addWidget(focusDetailLabel_);
    adaptiveDrillLabel_ = new QLabel(adaptiveDrillBox_);
    adaptiveDrillLabel_->setObjectName(QStringLiteral("adaptiveDrillLabel"));
    adaptiveDrillLabel_->setWordWrap(true);
    adaptiveDrillLabel_->setTextFormat(Qt::RichText);
    adaptiveDrillLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    adaptiveLayout->addWidget(adaptiveDrillLabel_);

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

    summaryBox_ = new QGroupBox(QStringLiteral("Results"), this);
    summaryBox_->setStyleSheet(theme::groupBoxStyleSheet());
    auto *summaryLayout = new QVBoxLayout(summaryBox_);
    summaryLabel_ = new QLabel(summaryBox_);
    summaryLabel_->setObjectName(QStringLiteral("practiceSummaryLabel"));
    summaryLabel_->setWordWrap(true);

    auto *summaryButtons = new QHBoxLayout();
    summaryRetryButton_ = new QPushButton(QStringLiteral("Again"), summaryBox_);
    theme::setPrimary(summaryRetryButton_);
    summaryRetryButton_->setObjectName(QStringLiteral("summaryRetryButton"));
    summaryRetryButton_->setAccessibleName(QStringLiteral("Type this passage again"));
    summaryNewPromptButton_ = new QPushButton(QStringLiteral("Next"), summaryBox_);
    summaryNewPromptButton_->setObjectName(QStringLiteral("summaryNewPromptButton"));
    summaryNewPromptButton_->setAccessibleName(QStringLiteral("Next passage"));
    summaryButtons->addWidget(summaryRetryButton_);
    summaryButtons->addWidget(summaryNewPromptButton_);
    summaryButtons->addStretch();
    summaryWeakSpotsButton_ = new QPushButton(QStringLiteral("Drill my weak spots"), summaryBox_);
    summaryWeakSpotsButton_->setObjectName(QStringLiteral("summaryWeakSpotsButton"));

    summaryLayout->addWidget(summaryLabel_);
    summaryLayout->addLayout(summaryButtons);
    summaryLayout->addWidget(summaryWeakSpotsButton_);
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
    center->addWidget(adaptiveDrillBox_);
    center->addWidget(typingWidget_, 1);
    center->addWidget(keyboardPanel_, 0, Qt::AlignHCenter);
    center->addWidget(keyboardGuidanceLabel_);

    auto *rightSide = new QVBoxLayout();
    rightSide->setSpacing(theme::metrics::spacing * 2);
    rightSide->addLayout(filterBar);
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
    connect(restartButton_, &QPushButton::clicked, this, &PracticeView::restartPrompt);
    connect(summaryRetryButton_, &QPushButton::clicked, this, &PracticeView::restartPrompt);
    connect(summaryNewPromptButton_, &QPushButton::clicked, this, &PracticeView::loadNextPrompt);
    connect(summaryWeakSpotsButton_, &QPushButton::clicked, this, [this]() { setSource(Source::WeakSpots); });
    // A slip on a focus key brings up its tip (a key first, else a letter run ending on it), right when it helps.
    connect(typingWidget_, &LiveTypingWidget::keyJudged, this, [this](char32_t, char32_t expected, bool correct) {
        if (correct || !activeDrill_ || focusOrder_.empty()) {
            return;
        }
        const std::string key =
            expected == U' ' ? std::string("space") : QString::fromUcs4(&expected, 1).toLower().toStdString();
        for (const bool runs : {false, true}) {
            for (std::size_t place = 0; place < focusOrder_.size(); ++place) {
                if (focusOrder_[place] >= activeDrill_->focus.size()) {
                    continue;
                }
                const std::string &target = activeDrill_->focus[focusOrder_[place]].target;
                const bool matches = runs ? target.size() > key.size() && target != "space" && target.ends_with(key)
                                          : target == key;
                if (matches) {
                    selectFocus(place);
                    return;
                }
            }
        }
    });
    connect(clearHistoryButton_, &QPushButton::clicked, this, &PracticeView::onClearHistoryClicked);
    connect(sourceCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::onSourceChanged);
    connect(categoryCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::onCategoryChanged);
    connect(difficultyCombo_, &QComboBox::currentIndexChanged, this, &PracticeView::onDifficultyChanged);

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

    // Every time the page appears: the header, then the choices, then the metric captions, then the history button.
    using typewriter::typed;
    typewriter::animateOnShow(this, {{typed(backButton_), heading, typed(restartButton_), typed(newPromptButton_)},
                                     {sourceLabel, categoryLabel, difficultyLabel},
                                     metricCaptions,
                                     {typed(clearHistoryButton_)}});

    QWidget::setTabOrder(backButton_, restartButton_);
    QWidget::setTabOrder(restartButton_, newPromptButton_);
    QWidget::setTabOrder(newPromptButton_, sourceCombo_);
    QWidget::setTabOrder(sourceCombo_, categoryCombo_);
    QWidget::setTabOrder(categoryCombo_, difficultyCombo_);
    QWidget::setTabOrder(difficultyCombo_, typingWidget_);
    QWidget::setTabOrder(typingWidget_, summaryRetryButton_);
    QWidget::setTabOrder(summaryRetryButton_, summaryNewPromptButton_);
    QWidget::setTabOrder(summaryNewPromptButton_, summaryWeakSpotsButton_);
    QWidget::setTabOrder(summaryWeakSpotsButton_, clearHistoryButton_);

    fillTopics();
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
    // Every focus target, not only the chip on show.
    QStringList parts;
    for (const std::size_t index : focusOrder_) {
        const application::FocusInsight &insight = activeDrill_->insights[index];
        parts << QString::fromStdString(insight.target + "  " + insight.finding) << QString::fromStdString(insight.tip);
        if (index < focusOutcomes_.size() && !focusOutcomes_[index].empty()) {
            parts << QStringLiteral("This drill: ") + outcomeWithoutName(insight, focusOutcomes_[index]);
        }
    }
    parts << QTextDocumentFragment::fromHtml(adaptiveDrillLabel_->text()).toPlainText();
    return parts.join(QLatin1Char('\n'));
}

bool PracticeView::isAdaptiveDrillVisible() const {
    return adaptiveDrillBox_->isVisible();
}

void PracticeView::loadNextPrompt() {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("start a new prompt"))) {
        return;
    }
    loadPrompt();
}

void PracticeView::loadPrompt() {
    metricsTimer_->stop();
    activeDrill_.reset();
    showFocus();
    adaptiveDrillBox_->setVisible(source_ == Source::WeakSpots);
    summaryBox_->setVisible(false);
    summaryLabel_->clear();

    if (source_ == Source::WeakSpots) {
        loadWeakSpotsDrill();
        return;
    }
    const application::PracticeFilter filter = currentFilter();
    if (source_ == Source::Sentences) {
        const domain::PracticePrompt prompt =
            sentences_.next(filter.category.value_or(std::string()), filter.difficulty).prompt;
        QString topic = QString::fromStdString(prompt.category);
        if (!topic.isEmpty()) {
            topic[0] = topic[0].toUpper();
        }
        showPrompt(prompt, QStringLiteral("Fresh sentences · %1 · %2").arg(topic, difficultyLabel(prompt.difficulty)));
        return;
    }

    if (!contentRepository_) {
        currentPromptId_.clear();
        promptMetaLabel_->setText(QStringLiteral("No practice content repository configured."));
        typingWidget_->setPrompt(QString());
        lastMetrics_ = {};
        applyMetricsToLabels(lastMetrics_);
        return;
    }
    const auto prompt = contentRepository_->nextPrompt(filter);
    if (!prompt.has_value()) {
        currentPromptId_.clear();
        promptMetaLabel_->setText(QStringLiteral("No passages match the chosen topic and level."));
        typingWidget_->setPrompt(QString());
        lastMetrics_ = {};
        applyMetricsToLabels(lastMetrics_);
        return;
    }
    QString topic = QString::fromStdString(prompt->category);
    if (!topic.isEmpty()) {
        topic[0] = topic[0].toUpper();
    }
    showPrompt(*prompt, QStringLiteral("Classic passage · %1 · %2").arg(topic, difficultyLabel(prompt->difficulty)));
}

void PracticeView::showPrompt(const domain::PracticePrompt &prompt, const QString &meta) {
    currentPromptId_ = prompt.id;
    promptMetaLabel_->setText(meta);
    typingWidget_->setPrompt(QString::fromStdString(prompt.text));
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

std::vector<std::string> PracticeView::learnedKeys() const {
    std::vector<std::string> keys;
    if (!lessonRepository_ || !progressService_) {
        return keys;
    }
    const domain::UserProfile &profile = progressService_->profile();
    for (const domain::Lesson &lesson : lessonRepository_->lessons()) {
        if (!profile.hasCompletedLesson(lesson.id)) {
            continue;
        }
        for (const std::string &key : lesson.targetKeys) {
            if (std::find(keys.begin(), keys.end(), key) == keys.end()) {
                keys.push_back(key);
            }
        }
    }
    return keys;
}

void PracticeView::loadWeakSpotsDrill() {
    const domain::UserProfile emptyProfile;
    const domain::UserProfile &profile = progressService_ ? progressService_->profile() : emptyProfile;
    std::optional<application::AdaptiveDrill> drill =
        adaptiveGenerator_ ? adaptiveGenerator_->recommend(profile, learnedKeys()) : std::nullopt;
    if (!drill) {
        // Nothing to drill yet: a fresh sentence passage, and the card says how a drill comes about.
        adaptiveDrillLabel_->setText(
            QStringLiteral("<p>No weak spots to work on yet. Type a few passages first: FlowType notes every slip and "
                           "pause, then writes drills around the keys you find hardest.</p>"));
        showPrompt(sentences_.next({}, domain::PracticeDifficulty::Easy).prompt,
                   QStringLiteral("Fresh sentences, until there is enough to drill"));
        return;
    }
    if (drill->personalized && !drill->insights.empty()) {
        adaptiveDrillLabel_->setText(QStringLiteral("<i>Most words below use these keys. Accuracy first: speed follows.</i>"));
    } else {
        adaptiveDrillLabel_->setText(
            QStringLiteral("<p>%1</p>").arg(QString::fromStdString(drill->explanation).toHtmlEscaped()));
    }
    const QString meta = drill->personalized && !drill->insights.empty()
                             ? QStringLiteral("Drill on your weak spots")
                             : QStringLiteral("Drill from the passages · %1").arg(QString::fromStdString(drill->prompt.category));
    domain::PracticePrompt prompt = drill->prompt;
    showPrompt(prompt, meta);
    currentPromptId_ = drill->personalized ? "adaptive:" + drill->prompt.id : drill->prompt.id;
    activeDrill_ = std::move(drill);
    showFocus();
}

void PracticeView::showFocus() {
    for (QPushButton *chip : focusChips_) {
        delete chip;
    }
    focusChips_.clear();
    focusOrder_.clear();
    focusShown_ = 0;
    const bool coached = activeDrill_ && activeDrill_->personalized && !activeDrill_->insights.empty();
    focusDetailLabel_->setVisible(coached);
    if (!coached) {
        focusDetailLabel_->clear();
        showFocusOutcomes(nullptr);
        return;
    }
    // The focus is drawn by lottery; the chips go by priority, so the clearest weakness comes first.
    const application::AdaptiveDrill &drill = *activeDrill_;
    for (std::size_t index = 0; index < drill.insights.size(); ++index) {
        focusOrder_.push_back(index);
    }
    if (drill.focus.size() == drill.insights.size()) {
        std::stable_sort(focusOrder_.begin(), focusOrder_.end(), [&drill](std::size_t left, std::size_t right) {
            return drill.focus[left].priority > drill.focus[right].priority;
        });
    }
    QWidget *previous = difficultyCombo_;
    for (std::size_t place = 0; place < focusOrder_.size(); ++place) {
        const application::FocusInsight &insight = drill.insights[focusOrder_[place]];
        auto *chip = new QPushButton(adaptiveDrillBox_);  // named by showFocusOutcomes
        chip->setObjectName(QStringLiteral("adaptiveFocusChip"));
        chip->setCheckable(true);
        chip->setFocusPolicy(Qt::TabFocus);  // a click leaves the passage focused for typing
        chip->setAccessibleName(QString::fromStdString(insight.target + ": " + insight.finding));
        connect(chip, &QPushButton::clicked, this, [this, place]() { selectFocus(place); });
        focusChipRow_->insertWidget(static_cast<int>(place), chip);  // before the stretch
        QWidget::setTabOrder(previous, chip);
        previous = chip;
        focusChips_.push_back(chip);
    }
    QWidget::setTabOrder(previous, typingWidget_);
    showFocusOutcomes(nullptr);
}

void PracticeView::selectFocus(std::size_t place) {
    if (!activeDrill_ || place >= focusOrder_.size()) {
        return;
    }
    focusShown_ = place;
    for (std::size_t chip = 0; chip < focusChips_.size(); ++chip) {
        focusChips_[chip]->setChecked(chip == place);
    }
    const std::size_t index = focusOrder_[place];
    const application::FocusInsight &insight = activeDrill_->insights[index];
    QString text = QStringLiteral("<b><big>%1</big></b>&nbsp;&nbsp;%2<br>%3")
                       .arg(QString::fromStdString(insight.target).toHtmlEscaped(),
                            QString::fromStdString(insight.finding).toHtmlEscaped(),
                            QString::fromStdString(insight.tip).toHtmlEscaped());
    if (index < focusOutcomes_.size() && !focusOutcomes_[index].empty()) {
        text += QStringLiteral("<br><b>This drill:</b> ") + outcomeWithoutName(insight, focusOutcomes_[index]).toHtmlEscaped();
    }
    focusDetailLabel_->setText(text);
}

void PracticeView::showFocusOutcomes(const domain::AttemptObservations *run) {
    focusOutcomes_.clear();
    focusOutcomeLabels_.clear();
    if (run && activeDrill_ && activeDrill_->focus.size() == activeDrill_->insights.size()) {
        for (const application::TargetAssessment &target : activeDrill_->focus) {
            focusOutcomes_.push_back(application::describeOutcome(target, *run));
            focusOutcomeLabels_.push_back(application::outcomeLabel(target, *run));
        }
    }
    adaptiveDrillBox_->setTitle(focusOutcomes_.empty() ? QStringLiteral("Why this drill")
                                                       : QStringLiteral("How the drill went"));
    for (std::size_t place = 0; place < focusChips_.size(); ++place) {
        const std::size_t index = focusOrder_[place];
        const application::FocusInsight &insight = activeDrill_->insights[index];
        const bool typed = index < focusOutcomeLabels_.size() && !focusOutcomeLabels_[index].empty();
        focusChips_[place]->setText(QStringLiteral("%1 \u00B7 %2").arg(
            QString::fromStdString(insight.target),
            QString::fromStdString(typed ? focusOutcomeLabels_[index] : insight.label)));
    }
    selectFocus(focusShown_);
}

void PracticeView::setSource(Source source) {
    const int index = sourceCombo_->findData(static_cast<int>(source));
    if (index == sourceCombo_->currentIndex()) {
        loadNextPrompt();
        return;
    }
    sourceCombo_->setCurrentIndex(index);  // onSourceChanged asks before leaving a half-typed passage
}

void PracticeView::onSourceChanged(int index) {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("switch what you practise"))) {
        const QSignalBlocker blocker(sourceCombo_);
        sourceCombo_->setCurrentIndex(previousSourceIndex_);
        return;
    }
    previousSourceIndex_ = index;
    source_ = static_cast<Source>(sourceCombo_->itemData(index).toInt());
    const bool drill = source_ == Source::WeakSpots;
    categoryLabel_->setVisible(!drill);
    categoryCombo_->setVisible(!drill);
    difficultyLabel_->setVisible(!drill);
    difficultyCombo_->setVisible(!drill);
    newPromptButton_->setText(drill ? QStringLiteral("New drill") : QStringLiteral("New passage"));
    fillTopics();
    loadPrompt();
}

void PracticeView::fillTopics() {
    const QString chosen = categoryCombo_->currentData().toString();
    std::vector<std::string> topics;
    if (source_ == Source::Classic) {
        if (contentRepository_) {
            topics = contentRepository_->categories();
        }
    } else {
        topics = sentences_.topics();
    }
    const QSignalBlocker blocker(categoryCombo_);
    categoryCombo_->clear();
    categoryCombo_->addItem(QStringLiteral("Any"), QString());
    for (const std::string &topic : topics) {
        QString name = QString::fromStdString(topic);
        const QString id = name;
        if (!name.isEmpty()) {
            name[0] = name[0].toUpper();
        }
        categoryCombo_->addItem(name, id);
    }
    const int keep = categoryCombo_->findData(chosen);
    categoryCombo_->setCurrentIndex(keep >= 0 ? keep : 0);
    previousCategoryIndex_ = categoryCombo_->currentIndex();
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

void PracticeView::restartPrompt() {
    if (!confirmDiscardCurrentAttempt(QStringLiteral("restart"))) {
        return;
    }
    metricsTimer_->stop();
    summaryBox_->setVisible(false);
    summaryLabel_->clear();
    showFocusOutcomes(nullptr);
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

    // What the run was and what stood out; for a drill, how each focus target went against before.
    const auto &attempt = typingWidget_->attempt();
    const domain::AttemptObservations observations =
        attempt.has_value() ? attempt->observations() : domain::AttemptObservations{};
    QStringList lines;
    lines << QStringLiteral("%1 WPM at %2% accuracy in %3s (raw %4 WPM)")
                 .arg(QString::number(lastMetrics_.wpm, 'f', 1), QString::number(lastMetrics_.accuracy, 'f', 1),
                      QString::number(lastMetrics_.durationSeconds, 'f', 1), QString::number(lastMetrics_.rawWpm, 'f', 1));
    lines << QStringLiteral("%1 of %2 characters right · %3 %4, %5 fixed")
                 .arg(lastMetrics_.correctCharacters)
                 .arg(lastMetrics_.promptLength)
                 .arg(lastMetrics_.errorEvents)
                 .arg(lastMetrics_.errorEvents == 1 ? QStringLiteral("slip") : QStringLiteral("slips"))
                 .arg(lastMetrics_.correctedCharacters);
    const std::string standout = application::describeRun(observations);
    lines << (standout.empty() ? QStringLiteral("No key stood out: an even run.") : QString::fromStdString(standout));
    summaryLabel_->setText(lines.join(QLatin1Char('\n')));
    showFocusOutcomes(&observations);  // a drill's focus targets say how they went on their chips, over the passage
    const bool drill = source_ == Source::WeakSpots;
    summaryNewPromptButton_->setAccessibleName(drill ? QStringLiteral("Next drill") : QStringLiteral("Next passage"));
    summaryWeakSpotsButton_->setVisible(!drill && progressService_ != nullptr);
    summaryBox_->setVisible(true);
    // The passage is finished, so the next step is a summary button: Enter types it again, Tab reaches Next.
    summaryRetryButton_->setFocus(Qt::OtherFocusReason);
    if (auto *scroll = findChild<QScrollArea *>(QStringLiteral("pageScrollArea"))) {
        QTimer::singleShot(0, scroll, [scroll, box = summaryBox_]() { scroll->ensureWidgetVisible(box); });
    }

    if (progressService_ && attempt.has_value()) {
        const auto result = domain::ScoreCalculator::toTestResult(*attempt, domain::SessionMode::Practice, currentPromptId_);
        const auto saveRes = progressService_->recordResult(result, observations);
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
    refreshHistorySummary();
    if (source_ == Source::WeakSpots) {
        loadPrompt();  // the drill on show was written for the previous user
    }
}

void PracticeView::refreshHistorySummary(const QString &saveWarning) {
    if (!progressService_) {
        return;
    }
    const auto &profile = progressService_->profile();
    QString text = QStringLiteral("%1 saved · average %2 WPM · best %3")
                       .arg(profile.totalAttempts() == 1 ? QStringLiteral("1 run")
                                                         : QStringLiteral("%1 runs").arg(profile.totalAttempts()))
                       .arg(QString::number(profile.averageWpm(), 'f', 1))
                       .arg(QString::number(profile.bestWpm(), 'f', 1));
    if (!saveWarning.isEmpty()) {
        text += QStringLiteral("\nSave warning: %1").arg(saveWarning);
    }
    historyLabel_->setText(text);
    clearHistoryButton_->setEnabled(profile.totalAttempts() > 0);
}

}  // namespace typing::ui
