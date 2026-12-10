#include "ui/TeachingView.h"

#include "domain/ScoreCalculator.h"
#include "ui/LiveTypingWidget.h"
#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QProgressBar>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <QStringList>
#include <utility>

namespace typing::ui {

namespace {

const domain::UserProfile& emptyProfile() {
    static const domain::UserProfile profile;
    return profile;
}

QString lessonKeyLabel(const std::string &key) {
    if (key == "space") {
        return QStringLiteral("Space");
    }
    if (key == "semicolon") {
        return QStringLiteral("semicolon (;)");
    }
    return QString::fromStdString(key).toUpper();
}

QString lessonKeysLabel(const std::vector<std::string> &keys) {
    QStringList labels;
    labels.reserve(static_cast<qsizetype>(keys.size()));
    for (const std::string &key : keys) {
        labels.push_back(lessonKeyLabel(key));
    }
    return labels.join(QStringLiteral(", "));
}

QString screenKindLabel(domain::LessonScreenKind kind) {
    switch (kind) {
        case domain::LessonScreenKind::Instruction:
            return QStringLiteral("Learn");
        case domain::LessonScreenKind::Typing:
            return QStringLiteral("Practice");
        case domain::LessonScreenKind::Reflection:
            return QStringLiteral("Review");
    }
    return QStringLiteral("Lesson");
}

}  // namespace

TeachingView::TeachingView(
    std::shared_ptr<const application::LessonRepository> lessonRepository,
    std::shared_ptr<application::ProgressService> progressService,
    QWidget *parent)
    : QWidget(parent),
      runner_(std::move(lessonRepository)),
      progressService_(std::move(progressService)) {
    setMaximumWidth(720);
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(32, 24, 32, 24);
    pages_ = new QStackedWidget(this);
    buildCoursePage();
    buildLessonPage();
    buildCompletionPage();

    pages_->addWidget(coursePage_);
    pages_->addWidget(lessonPage_);
    pages_->addWidget(completionPage_);
    rootLayout->addWidget(pages_);

    populateLessons();

    connect(lessonList_, &QListWidget::currentRowChanged,
            this, &TeachingView::updateSelectedLessonDetails);
    connect(startButton_, &QPushButton::clicked,
            this, &TeachingView::startSelectedLesson);
    connect(continueButton_, &QPushButton::clicked,
            this, &TeachingView::continueCurrentScreen);
    connect(pauseButton_, &QPushButton::clicked,
            this, &TeachingView::togglePause);
    connect(restartButton_, &QPushButton::clicked,
            this, &TeachingView::restartCurrentScreen);
}

bool TeachingView::isCoursePageVisible() const {
    return pages_->currentWidget() == coursePage_;
}

bool TeachingView::isLessonPageVisible() const {
    return pages_->currentWidget() == lessonPage_;
}

bool TeachingView::isCompletionPageVisible() const {
    return pages_->currentWidget() == completionPage_;
}

QString TeachingView::screenInstructionText() const {
    return screenInstructionLabel_->text();
}

QString TeachingView::fingerGuidanceText() const {
    return fingerGuidanceLabel_->text();
}

void TeachingView::buildCoursePage() {
    coursePage_ = new QWidget(this);
    auto *layout = new QVBoxLayout(coursePage_);

    auto *topBar = new QHBoxLayout();
    auto *backButton = new QPushButton(QStringLiteral("Back to modes"), coursePage_);
    backButton->setObjectName(QStringLiteral("teachingBackButton"));
    backButton->setAccessibleName(QStringLiteral("Back to modes from Teaching"));
    auto *heading = new QLabel(QStringLiteral("Teaching Mode"), coursePage_);
    QFont headingFont = heading->font();
    headingFont.setPointSize(18);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    topBar->addWidget(backButton);
    topBar->addWidget(heading);
    topBar->addStretch();

    lessonList_ = new QListWidget(coursePage_);
    lessonList_->setObjectName(QStringLiteral("lessonList"));
    lessonList_->setMinimumHeight(180);
    lessonList_->setStyleSheet(QStringLiteral(
        "QListWidget { background: palette(base); border: 1px solid palette(mid); "
        "border-radius: 12px; padding: 6px; }"
        "QListWidget::item { padding: 12px 10px; border-radius: 7px; }"
        "QListWidget::item:selected { background: palette(highlight); color: palette(highlighted-text); }"));
    courseDetailsLabel_ = new QLabel(coursePage_);
    courseDetailsLabel_->setWordWrap(true);
    courseDetailsLabel_->setStyleSheet(QStringLiteral(
        "QLabel { background: palette(base); border: 1px solid palette(mid); "
        "border-radius: 12px; padding: 14px; }"));
    startButton_ = new QPushButton(QStringLiteral("Start lesson"), coursePage_);
    startButton_->setObjectName(QStringLiteral("lessonStartButton"));

    layout->addLayout(topBar);
    layout->addWidget(new QLabel(
        QStringLiteral("Choose a lesson. You can open any lesson and repeat it whenever you like."),
        coursePage_));
    layout->addWidget(lessonList_, 1);
    layout->addWidget(courseDetailsLabel_);
    layout->addWidget(startButton_);

    QWidget::setTabOrder(backButton, lessonList_);
    QWidget::setTabOrder(lessonList_, startButton_);

    connect(backButton, &QPushButton::clicked, this, &TeachingView::backRequested);
}

void TeachingView::buildLessonPage() {
    lessonPage_ = new QWidget(this);
    auto *layout = new QVBoxLayout(lessonPage_);

    auto *topBar = new QHBoxLayout();
    auto *backButton = new QPushButton(QStringLiteral("Back to lessons"), lessonPage_);
    backButton->setObjectName(QStringLiteral("backToCourseListButton"));
    backButton->setAccessibleName(QStringLiteral("Back to lessons"));
    lessonTitleLabel_ = new QLabel(lessonPage_);
    QFont titleFont = lessonTitleLabel_->font();
    titleFont.setPointSize(17);
    titleFont.setBold(true);
    lessonTitleLabel_->setFont(titleFont);
    lessonTitleLabel_->setObjectName(QStringLiteral("lessonTitleLabel"));
    screenProgressLabel_ = new QLabel(lessonPage_);
    topBar->addWidget(backButton);
    topBar->addWidget(lessonTitleLabel_);
    topBar->addStretch();
    topBar->addWidget(screenProgressLabel_);

    progressLine_ = new QProgressBar(lessonPage_);
    progressLine_->setObjectName(QStringLiteral("lessonProgressLine"));
    progressLine_->setTextVisible(false);
    progressLine_->setFixedHeight(4);
    progressLine_->setRange(0, 100);
    progressLine_->setStyleSheet(QStringLiteral(
        "QProgressBar { border: 0; border-radius: 2px; background: palette(mid); }"
        "QProgressBar::chunk { border-radius: 2px; background: palette(highlight); }"));

    lessonGuidanceLabel_ = new QLabel(lessonPage_);
    lessonGuidanceLabel_->setWordWrap(true);
    fingerGuidanceLabel_ = new QLabel(lessonPage_);
    fingerGuidanceLabel_->setWordWrap(true);
    screenInstructionLabel_ = new QLabel(lessonPage_);
    screenInstructionLabel_->setWordWrap(true);

    screenContentStack_ = new QStackedWidget(lessonPage_);
    instructionPanelLabel_ = new QLabel(screenContentStack_);
    instructionPanelLabel_->setStyleSheet(QStringLiteral(
        "QLabel { background: palette(base); border: 1px solid palette(mid); "
        "border-radius: 14px; padding: 20px; }"));
    instructionPanelLabel_->setWordWrap(true);
    typingWidget_ = new LiveTypingWidget(screenContentStack_);
    typingWidget_->setObjectName(QStringLiteral("lessonTypingWidget"));
    reflectionLabel_ = new QLabel(screenContentStack_);
    reflectionLabel_->setWordWrap(true);
    reflectionLabel_->setStyleSheet(QStringLiteral(
        "QLabel { background: palette(base); border: 1px solid palette(mid); "
        "border-radius: 14px; padding: 20px; }"));
    screenContentStack_->addWidget(instructionPanelLabel_);
    screenContentStack_->addWidget(typingWidget_);
    screenContentStack_->addWidget(reflectionLabel_);
    keyboardWidget_ = new KeyboardWidget(lessonPage_);
    keyboardWidget_->setVisible(false);
    keyboardGuidanceLabel_ = new QLabel(lessonPage_);
    keyboardGuidanceLabel_->setObjectName(QStringLiteral("lessonKeyboardGuidance"));
    keyboardGuidanceLabel_->setAlignment(Qt::AlignCenter);
    keyboardGuidanceLabel_->setWordWrap(true);

    screenFeedbackLabel_ = new QLabel(lessonPage_);
    screenFeedbackLabel_->setWordWrap(true);
    screenFeedbackLabel_->setObjectName(QStringLiteral("lessonResultFeedback"));
    screenFeedbackLabel_->setStyleSheet(QStringLiteral(
        "QLabel { background: palette(base); border: 1px solid palette(mid); "
        "border-radius: 12px; padding: 10px 14px; }"));

    auto *actions = new QHBoxLayout();
    pauseButton_ = new QPushButton(QStringLiteral("Pause"), lessonPage_);
    pauseButton_->setObjectName(QStringLiteral("lessonPauseButton"));
    restartButton_ = new QPushButton(QStringLiteral("Restart screen"), lessonPage_);
    restartButton_->setObjectName(QStringLiteral("lessonRestartButton"));
    continueButton_ = new QPushButton(QStringLiteral("Continue"), lessonPage_);
    continueButton_->setObjectName(QStringLiteral("lessonContinueButton"));
    actions->addWidget(pauseButton_);
    actions->addWidget(restartButton_);
    actions->addStretch();
    actions->addWidget(continueButton_);

    layout->addLayout(topBar);
    layout->addWidget(progressLine_);
    layout->addWidget(lessonGuidanceLabel_);
    layout->addWidget(fingerGuidanceLabel_);
    layout->addWidget(screenInstructionLabel_);
    layout->addWidget(screenContentStack_, 1);
    layout->addWidget(keyboardWidget_);
    layout->addWidget(keyboardGuidanceLabel_);
    layout->addWidget(screenFeedbackLabel_);
    layout->addLayout(actions);

    QWidget::setTabOrder(backButton, typingWidget_);
    QWidget::setTabOrder(typingWidget_, pauseButton_);
    QWidget::setTabOrder(pauseButton_, restartButton_);
    QWidget::setTabOrder(restartButton_, continueButton_);

    connect(backButton, &QPushButton::clicked, this, &TeachingView::returnToCourseList);
    connect(typingWidget_, &LiveTypingWidget::attemptCompleted,
            this, &TeachingView::onTypingScreenCompleted);
    connect(typingWidget_, &LiveTypingWidget::attemptUpdated, this, [this]() {
        const auto& attempt = typingWidget_->attempt();
        progressLine_->setValue(attempt && attempt->promptLength() > 0
            ? static_cast<int>(100 * attempt->typedLength() / attempt->promptLength()) : 0);
        const char32_t expected = typingWidget_->currentExpected();
        keyboardWidget_->setTarget(expected);
        if (expected == 0) {
            keyboardGuidanceLabel_->setText(QStringLiteral("Passage complete"));
        } else {
            const auto& layout = application::KeyboardLayout::usQwerty();
            const auto* key = layout.find(expected);
            const QString keyName = key ? QString::fromStdString(key->label) : QString::fromUcs4(&expected, 1);
            keyboardGuidanceLabel_->setText(QStringLiteral("Next: %1 · %2")
                .arg(keyName, QString::fromStdString(layout.fingerLabel(expected))));
        }
    });
    connect(typingWidget_, &LiveTypingWidget::keyJudged, this,
            [this](char32_t typed, char32_t, bool correct) {
                correct ? keyboardWidget_->flashPressed(typed) : keyboardWidget_->flashWrong(typed);
            });
}

void TeachingView::buildCompletionPage() {
    completionPage_ = new QWidget(this);
    auto *layout = new QVBoxLayout(completionPage_);
    layout->addStretch();

    completionTitleLabel_ = new QLabel(completionPage_);
    QFont titleFont = completionTitleLabel_->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    completionTitleLabel_->setFont(titleFont);
    completionTitleLabel_->setAlignment(Qt::AlignCenter);

    completionReviewLabel_ = new QLabel(completionPage_);
    completionReviewLabel_->setWordWrap(true);
    completionReviewLabel_->setAlignment(Qt::AlignCenter);

    auto *actions = new QHBoxLayout();
    auto *repeatButton = new QPushButton(QStringLiteral("Repeat lesson"), completionPage_);
    repeatButton->setObjectName(QStringLiteral("repeatLessonButton"));
    auto *returnButton = new QPushButton(QStringLiteral("Return to lessons"), completionPage_);
    returnButton->setObjectName(QStringLiteral("returnToLessonsButton"));
    repeatButton->setAccessibleName(QStringLiteral("Repeat this lesson"));
    returnButton->setAccessibleName(QStringLiteral("Return to the lesson list"));
    actions->addStretch();
    actions->addWidget(repeatButton);
    actions->addWidget(returnButton);
    actions->addStretch();

    layout->addWidget(completionTitleLabel_);
    layout->addWidget(completionReviewLabel_);
    layout->addLayout(actions);
    layout->addStretch();

    QWidget::setTabOrder(repeatButton, returnButton);

    connect(repeatButton, &QPushButton::clicked, this, &TeachingView::repeatCurrentLesson);
    connect(returnButton, &QPushButton::clicked, this, &TeachingView::returnToCourseList);
}

void TeachingView::populateLessons(const std::string& selectedLessonId) {
    lessonList_->clear();
    int selectedRow = -1;
    for (const domain::Lesson &lesson : runner_.availableLessons()) {
        const domain::UserProfile& profile = progressService_
                                                 ? progressService_->profile()
                                                 : emptyProfile();
        const domain::LessonProgress *progress = profile.lessonProgressFor(lesson.id);
        const bool unlocked = runner_.isLessonUnlocked(lesson.id, profile);
        QString state = QStringLiteral("Locked");
        if (progress && progress->completed) {
            state = QStringLiteral("Complete · %1 attempts · best %2%")
                        .arg(progress->attempts)
                        .arg(QString::number(progress->bestAccuracy, 'f', 0));
            const int stars = progress->bestAccuracy >= 98.0 ? 3 :
                              progress->bestAccuracy >= 95.0 ? 2 :
                              progress->bestAccuracy >= lesson.completion.minimumAccuracyPercent ? 1 : 0;
            state += QStringLiteral(" · %1/3 stars").arg(stars);
        } else if (unlocked) {
            state = QStringLiteral("Ready");
        }
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  ·  %2  —  %3")
                .arg(QString::number(lesson.order), QString::fromStdString(lesson.title), state),
            lessonList_);
        item->setData(Qt::UserRole, QString::fromStdString(lesson.id));
        item->setData(Qt::UserRole + 1, lessonKeysLabel(lesson.targetKeys));
        if (lesson.id == selectedLessonId) {
            selectedRow = lessonList_->row(item);
        }
    }
    if (lessonList_->count() > 0) {
        lessonList_->setCurrentRow(selectedRow >= 0 ? selectedRow : 0);
    }
    updateSelectedLessonDetails();
}

void TeachingView::updateSelectedLessonDetails() {
    const int row = lessonList_->currentRow();
    const auto &lessons = runner_.availableLessons();
    if (row < 0 || static_cast<std::size_t>(row) >= lessons.size()) {
        courseDetailsLabel_->setText(QStringLiteral("No lessons are available."));
        startButton_->setEnabled(false);
        return;
    }

    const domain::Lesson &lesson = lessons[static_cast<std::size_t>(row)];
    const domain::UserProfile& profile = progressService_
                                             ? progressService_->profile()
                                             : emptyProfile();
    const domain::LessonProgress *progress = profile.lessonProgressFor(lesson.id);
    const bool unlocked = runner_.isLessonUnlocked(lesson.id, profile);
    QString progressSummary = QStringLiteral("Status: Locked — complete the previous lesson first.");
    if (progress && progress->completed) {
        progressSummary = QStringLiteral("Completed %1 time(s) · best %2% · latest %3%")
                              .arg(progress->attempts)
                              .arg(QString::number(progress->bestAccuracy, 'f', 1))
                              .arg(QString::number(progress->latestAccuracy, 'f', 1));
    } else if (unlocked) {
        progressSummary = QStringLiteral("Status: Ready to start");
    }
    courseDetailsLabel_->setText(
        QStringLiteral("Keys: %1\n%2\n%3\n%4")
            .arg(lessonKeysLabel(lesson.targetKeys),
                 QString::fromStdString(lesson.instruction),
                 QString::fromStdString(lesson.fingerGuidance),
                 progressSummary));
    startButton_->setEnabled(unlocked);
}

std::string TeachingView::selectedLessonId() const {
    const QListWidgetItem *item = lessonList_->currentItem();
    return item ? item->data(Qt::UserRole).toString().toStdString() : std::string{};
}

void TeachingView::startSelectedLesson() {
    const std::string lessonId = selectedLessonId();
    const domain::UserProfile& profile = progressService_
                                             ? progressService_->profile()
                                             : emptyProfile();
    if (lessonId.empty() || !runner_.isLessonUnlocked(lessonId, profile) ||
        !runner_.startLesson(lessonId)) {
        return;
    }
    pages_->setCurrentWidget(lessonPage_);
    renderCurrentScreen();
}

void TeachingView::returnToCourseList() {
    std::string selectionToRestore = selectedLessonId();
    if (runner_.currentLesson()) {
        selectionToRestore = runner_.currentLesson()->id;
    } else if (!completedLessonId_.empty()) {
        selectionToRestore = completedLessonId_;
    }
    typingWidget_->setPaused(false);
    typingWidget_->setPrompt(QString());
    runner_.returnToCourseList();
    completedLessonId_.clear();
    screenFeedbackLabel_->clear();
    pauseButton_->setText(QStringLiteral("Pause"));
    populateLessons(selectionToRestore);
    pages_->setCurrentWidget(coursePage_);
    lessonList_->setFocus(Qt::OtherFocusReason);
}

void TeachingView::restartCurrentScreen() {
    if (!runner_.currentScreen() ||
        runner_.currentScreen()->kind != domain::LessonScreenKind::Typing) {
        return;
    }
    typingWidget_->setPaused(false);
    typingWidget_->restart();
    screenFeedbackLabel_->clear();
    continueButton_->setEnabled(false);
    continueButton_->setText(QStringLiteral("Continue"));
    pauseButton_->setText(QStringLiteral("Pause"));
    typingWidget_->setFocus(Qt::OtherFocusReason);
}

void TeachingView::togglePause() {
    if (!typingWidget_->attempt().has_value() || typingWidget_->attempt()->isComplete()) {
        return;
    }
    const bool pause = !typingWidget_->isPaused();
    typingWidget_->setPaused(pause);
    pauseButton_->setText(pause ? QStringLiteral("Resume") : QStringLiteral("Pause"));
    if (!pause) {
        typingWidget_->setFocus(Qt::OtherFocusReason);
    }
}

void TeachingView::continueCurrentScreen() {
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!screen) {
        return;
    }

    double accuracy = 100.0;
    if (screen->kind == domain::LessonScreenKind::Typing) {
        if (!typingWidget_->attempt().has_value() || !typingWidget_->attempt()->isComplete()) {
            return;
        }
        accuracy = domain::ScoreCalculator::evaluate(*typingWidget_->attempt()).accuracy;
    }

    const application::ScreenTransition transition = runner_.completeCurrentScreen(accuracy);
    switch (transition) {
        case application::ScreenTransition::Advanced:
            renderCurrentScreen();
            break;
        case application::ScreenTransition::RetryRequired:
            screenFeedbackLabel_->setText(
                QStringLiteral("Complete the typing screens with at least %1% accuracy before finishing this lesson.")
                    .arg(QString::number(runner_.currentLesson()->completion.minimumAccuracyPercent, 'f', 0)));
            break;
        case application::ScreenTransition::Completed:
            showCompletionPage();
            break;
        case application::ScreenTransition::NoActiveLesson:
            break;
    }
}

void TeachingView::onTypingScreenCompleted() {
    const domain::Lesson *lesson = runner_.currentLesson();
    if (!lesson) {
        return;
    }
    const domain::ScoreMetrics metrics = domain::ScoreCalculator::evaluate(*typingWidget_->attempt());
    const double threshold = lesson->completion.minimumAccuracyPercent;
    if (metrics.accuracy >= threshold) {
        screenFeedbackLabel_->setText(
            QStringLiteral("Screen complete · %1 WPM · %2% accuracy · %3 errors. Continue when you're ready.")
                .arg(QString::number(metrics.wpm, 'f', 1),
                     QString::number(metrics.accuracy, 'f', 1))
                .arg(metrics.incorrectCharacters));
        continueButton_->setEnabled(true);
        const bool lastScreen = runner_.currentScreenIndex() + 1 == lesson->screens.size();
        continueButton_->setText(lastScreen ? QStringLiteral("Finish lesson")
                                            : QStringLiteral("Next screen"));
    } else {
        screenFeedbackLabel_->setText(
            QStringLiteral("You reached %1% accuracy with %2 errors. This screen needs %3%. Restart it and try again.")
                .arg(QString::number(metrics.accuracy, 'f', 1))
                .arg(metrics.incorrectCharacters)
                .arg(QString::number(threshold, 'f', 0)));
        continueButton_->setEnabled(false);
    }
    pauseButton_->setEnabled(false);
}

void TeachingView::repeatCurrentLesson() {
    if (completedLessonId_.empty() || !runner_.startLesson(completedLessonId_)) {
        return;
    }
    pages_->setCurrentWidget(lessonPage_);
    renderCurrentScreen();
}

void TeachingView::renderCurrentScreen() {
    const domain::Lesson *lesson = runner_.currentLesson();
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!lesson || !screen) {
        return;
    }
    progressLine_->setValue(0);
    if (screen->kind != domain::LessonScreenKind::Typing) {
        typingWidget_->setPaused(false);
        typingWidget_->setPrompt(QString());
    }

    lessonTitleLabel_->setText(QString::fromStdString(lesson->title));
    screenProgressLabel_->setText(
        QStringLiteral("Screen %1 of %2 · %3")
            .arg(runner_.currentScreenIndex() + 1)
            .arg(lesson->screens.size())
            .arg(screenKindLabel(screen->kind)));
    lessonGuidanceLabel_->setText(QString::fromStdString(lesson->instruction));
    keyboardWidget_->setLessonKeys(lesson->targetKeys);
    fingerGuidanceLabel_->setText(
        QStringLiteral("Hand and finger guidance: %1")
            .arg(QString::fromStdString(lesson->fingerGuidance)));
    screenInstructionLabel_->setText(QString::fromStdString(screen->instruction));
    instructionPanelLabel_->setText(QString::fromStdString(screen->instruction));
    reflectionLabel_->setText(QString::fromStdString(screen->instruction));
    screenFeedbackLabel_->clear();

    pauseButton_->setEnabled(true);
    pauseButton_->setVisible(screen->kind == domain::LessonScreenKind::Typing);
    restartButton_->setVisible(screen->kind == domain::LessonScreenKind::Typing);
    continueButton_->setVisible(screen->kind != domain::LessonScreenKind::Typing);
    continueButton_->setEnabled(screen->kind != domain::LessonScreenKind::Typing);
    continueButton_->setText(QStringLiteral("Continue"));

    switch (screen->kind) {
        case domain::LessonScreenKind::Instruction:
            keyboardWidget_->setVisible(false);
            keyboardGuidanceLabel_->setVisible(false);
            keyboardWidget_->setTarget(0);
            screenInstructionLabel_->setVisible(false);
            screenContentStack_->setCurrentWidget(instructionPanelLabel_);
            continueButton_->setFocus(Qt::OtherFocusReason);
            break;
        case domain::LessonScreenKind::Typing:
            keyboardWidget_->setVisible(true);
            keyboardGuidanceLabel_->setVisible(true);
            screenInstructionLabel_->setVisible(true);
            screenContentStack_->setCurrentWidget(typingWidget_);
            typingWidget_->setPrompt(QString::fromStdString(screen->text));
            keyboardWidget_->setTarget(typingWidget_->currentExpected());
            typingWidget_->setFocus(Qt::OtherFocusReason);
            continueButton_->setVisible(true);
            continueButton_->setEnabled(false);
            break;
        case domain::LessonScreenKind::Reflection:
            keyboardWidget_->setVisible(false);
            keyboardGuidanceLabel_->setVisible(false);
            keyboardWidget_->setTarget(0);
            screenInstructionLabel_->setVisible(false);
            screenContentStack_->setCurrentWidget(reflectionLabel_);
            continueButton_->setFocus(Qt::OtherFocusReason);
            break;
    }
}

void TeachingView::showCompletionPage() {
    const domain::Lesson *lesson = runner_.currentLesson();
    if (!lesson) {
        return;
    }
    completedLessonId_ = lesson->id;
    application::ProgressSaveResult saveResult{true, {}};
    if (progressService_) {
        saveResult = progressService_->recordLessonCompletion(
            lesson->id, runner_.lessonAccuracy());
    }
    const domain::UserProfile& profile = progressService_
                                             ? progressService_->profile()
                                             : emptyProfile();
    const domain::LessonProgress *progress = profile.lessonProgressFor(lesson->id);
    QString savedProgress = progress
                                ? QStringLiteral("Attempts: %1 · best accuracy: %2% · latest: %3%")
                                      .arg(progress->attempts)
                                      .arg(QString::number(progress->bestAccuracy, 'f', 1))
                                      .arg(QString::number(progress->latestAccuracy, 'f', 1))
                                : QStringLiteral("Lesson complete.");
    const double bestAccuracy = progress ? progress->bestAccuracy : runner_.lessonAccuracy();
    const int stars = bestAccuracy >= 98.0 ? 3 : bestAccuracy >= 95.0 ? 2 :
                      bestAccuracy >= lesson->completion.minimumAccuracyPercent ? 1 : 0;
    savedProgress += QStringLiteral(" · %1 of 3 stars").arg(stars);
    if (!saveResult.ok) {
        savedProgress += QStringLiteral("\nProgress save warning: %1")
                             .arg(QString::fromStdString(saveResult.errorMessage));
    }
    completionTitleLabel_->setText(QStringLiteral("Lesson complete: %1")
                                       .arg(QString::fromStdString(lesson->title)));
    completionReviewLabel_->setText(
        QStringLiteral("You practiced %1.\n%2\n\n%3\n%4\n\nYou can repeat this lesson or return to the course.")
            .arg(lessonKeysLabel(lesson->targetKeys),
                 savedProgress,
                 QString::fromStdString(lesson->instruction),
                 QString::fromStdString(lesson->fingerGuidance)));
    pages_->setCurrentWidget(completionPage_);
    completionPage_->findChild<QPushButton *>(QStringLiteral("repeatLessonButton"))
        ->setFocus(Qt::OtherFocusReason);
}

}  // namespace typing::ui
