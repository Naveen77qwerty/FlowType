#include "ui/TeachingView.h"

#include "domain/ScoreCalculator.h"
#include "ui/LiveTypingWidget.h"
#include "application/KeyboardLayout.h"
#include "ui/KeyboardPanel.h"
#include "ui/KeyboardWidget.h"
#include "ui/LessonCards.h"
#include "ui/LessonListDelegate.h"
#include "application/StarRating.h"
#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include <QEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <QStringList>
#include <algorithm>
#include <map>
#include <utility>

namespace typing::ui {

namespace {

const domain::UserProfile& emptyProfile() {
    static const domain::UserProfile profile;
    return profile;
}

/// A key as the learner reads it: named keys in title case, and every other key by what the current layout prints
/// there: letters and digits as on the cap, punctuation by name with its symbol, so the quote key reads
/// "apostrophe (')" on US and "´" on a layout with an accent key there.
QString lessonKeyLabel(const std::string &key) {
    static const std::map<std::string, QString> names = {
        {"space", QStringLiteral("Space")}, {"enter", QStringLiteral("Enter")},
        {"tab", QStringLiteral("Tab")},     {"shift", QStringLiteral("Shift")}};
    const auto named = names.find(key);
    if (named != names.end()) {
        return named->second;
    }
    const application::KeyInfo *info = application::KeyboardLayout::current().findById(key);
    if (!info) {
        return QString::fromStdString(key).toUpper();
    }
    const QString name = QString::fromStdString(application::keyName(*info));
    const QString glyph = QString::fromUcs4(&info->base, 1);
    return name == glyph || QChar::isLetterOrNumber(info->base) ? name : QStringLiteral("%1 (%2)").arg(name, glyph);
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
        case domain::LessonScreenKind::FreeResponse:
            return QStringLiteral("Write");
        case domain::LessonScreenKind::TimedTest:
            return QStringLiteral("Timed test");
        case domain::LessonScreenKind::PersonalizedPractice:
            return QStringLiteral("Upcoming feature");
    }
    return QStringLiteral("Lesson");
}

/// Screens that are answered by typing a passage in the live typing widget. Personalized practice is not built yet,
/// so its screen is a notice and does not type anything.
bool usesTypingWidget(domain::LessonScreenKind kind) {
    return kind == domain::LessonScreenKind::Typing ||
           kind == domain::LessonScreenKind::TimedTest;
}

/// A lesson that is only an introduction to personalized practice and the practice itself. A lesson that also teaches
/// keys or types passages is played from its start as usual.
bool isPersonalizedPracticeLesson(const domain::Lesson &lesson) {
    const auto isIntroduction = [](const domain::LessonScreen &screen) {
        return screen.kind == domain::LessonScreenKind::Instruction && screen.targetKey.empty();
    };
    const auto isPractice = [](const domain::LessonScreen &screen) {
        return screen.kind == domain::LessonScreenKind::PersonalizedPractice;
    };
    return std::any_of(lesson.screens.begin(), lesson.screens.end(), isPractice) &&
           std::all_of(lesson.screens.begin(), lesson.screens.end(), [&](const domain::LessonScreen &screen) {
               return isIntroduction(screen) || isPractice(screen);
           });
}

int countWords(const QString &text) {
    return text.simplified().isEmpty() ? 0 : text.simplified().count(QLatin1Char(' ')) + 1;
}

QString formatSeconds(int seconds) {
    seconds = qMax(0, seconds);
    return QStringLiteral("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

/// Returns the character that types the key with this id (for example "space" -> ' '), or its Shift character
/// ("1" -> '!') when `shifted`.
char32_t characterForKeyId(const std::string &keyId, bool shifted = false) {
    for (const auto &key : application::KeyboardLayout::current().keys()) {
        if (key.id == keyId) {
            return shifted && key.shifted != 0 ? key.shifted : key.base;
        }
    }
    return 0;
}

/// What the key's cap shows: the printed symbol for punctuation and Shift characters ("'", "!"), else its name.
QString capLabel(const domain::LessonScreen &screen) {
    const char32_t c = characterForKeyId(screen.targetKey, screen.targetShifted);
    if (c > U' ' && !QChar::isLetterOrNumber(c)) {
        return QString::fromUcs4(&c, 1);
    }
    return lessonKeyLabel(screen.targetKey);
}

/// What a key-finding screen asks for, as the learner reads it: "J", "Space", or "!" for a Shift character.
QString targetLabel(const domain::LessonScreen &screen) {
    if (screen.targetShifted) {
        const char32_t c = characterForKeyId(screen.targetKey, true);
        return QString::fromUcs4(&c, 1);
    }
    return lessonKeyLabel(screen.targetKey);
}

}  // namespace

TeachingView::TeachingView(
    std::shared_ptr<const application::LessonRepository> lessonRepository,
    std::shared_ptr<application::ProgressService> progressService,
    QWidget *parent)
    : QWidget(parent),
      lessons_(std::make_shared<application::LayoutLessonRepository>(std::move(lessonRepository),
                                                                      application::KeyboardLayout::current())),
      runner_(lessons_),
      progressService_(std::move(progressService)) {
    auto *rootLayout = theme::makeCenteredColumn(this, theme::metrics::wideColumnWidth);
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
    connect(keyboardPanel_, &KeyboardPanel::layoutChosen, this, &TeachingView::layoutChosen);
    connect(keyboardPanel_, &KeyboardPanel::settingsRequested, this, [this]() {
        if (!typingWidget_->isPaused()) {
            togglePause();  // time spent in settings must not count against the lesson; it waits at Resume
        }
        emit settingsRequested();
    });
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
    return screenInstructionLabel_->fullText();
}

QString TeachingView::fingerGuidanceText() const {
    return fingerGuidanceLabel_->fullText();
}

void TeachingView::buildCoursePage() {
    coursePage_ = new QWidget(this);
    auto *layout = theme::centerInside(coursePage_);

    auto *topBar = new QHBoxLayout();
    topBar->setSpacing(theme::metrics::headerSpacing);
    auto *courseBack = new typewriter::TypewriterButton(QStringLiteral("Back"), coursePage_);
    auto *backButton = courseBack;
    backButton->setObjectName(QStringLiteral("teachingBackButton"));
    backButton->setAccessibleName(QStringLiteral("Back to modes from Lessons"));
    auto *courseHeading = new typewriter::TypewriterLabel(QStringLiteral("Lessons"), coursePage_);
    auto *heading = courseHeading;
    theme::setTextRole(heading, theme::TextRole::Heading);
    topBar->addWidget(backButton);
    topBar->addWidget(heading);
    topBar->addStretch();

    lessonList_ = new QListWidget(coursePage_);
    lessonList_->setObjectName(QStringLiteral("lessonList"));
    lessonList_->setMinimumHeight(180);
    lessonList_->setItemDelegate(new LessonListDelegate(lessonList_));
    lessonList_->setUniformItemSizes(false);
    lessonList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    lessonList_->setTextElideMode(Qt::ElideRight);
    courseDetailsLabel_ = new QLabel(coursePage_);
    courseDetailsLabel_->setWordWrap(true);
    courseDetailsLabel_->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QLabel")));
    startButton_ = new typewriter::TypewriterButton(QStringLiteral("Start lesson"), coursePage_);
    startButton_->setObjectName(QStringLiteral("lessonStartButton"));
    startButton_->setDefault(true);
    theme::setPrimary(startButton_);

    layout->addLayout(topBar);
    auto *courseIntro = new typewriter::TypewriterLabel(
        QStringLiteral("Lessons unlock in order. You can repeat completed lessons whenever you like."), coursePage_);
    courseIntro->setWordWrap(true);
    layout->addWidget(courseIntro);
    layout->addWidget(lessonList_, 1);
    layout->addWidget(courseDetailsLabel_);
    layout->addWidget(startButton_);

    QWidget::setTabOrder(backButton, lessonList_);
    QWidget::setTabOrder(lessonList_, startButton_);

    connect(backButton, &QPushButton::clicked, this, &TeachingView::backRequested);
    typewriter::animateOnShow(coursePage_, {{courseBack, courseHeading}, {courseIntro}, {typewriter::typed(startButton_)}});
}

void TeachingView::buildLessonPage() {
    lessonPage_ = new QWidget(this);
    auto *layout = new QVBoxLayout(lessonPage_);

    auto *topBar = new QHBoxLayout();
    topBar->setSpacing(theme::metrics::headerSpacing);
    auto *lessonBack = new typewriter::TypewriterButton(QStringLiteral("Back"), lessonPage_);
    auto *backButton = lessonBack;
    backButton->setObjectName(QStringLiteral("backToCourseListButton"));
    backButton->setAccessibleName(QStringLiteral("Back to lessons"));
    lessonTitleLabel_ = new QLabel(lessonPage_);
    theme::setTextRole(lessonTitleLabel_, theme::TextRole::Heading);
    lessonTitleLabel_->setObjectName(QStringLiteral("lessonTitleLabel"));
    screenProgressLabel_ = new QLabel(lessonPage_);
    screenProgressLabel_->setAccessibleName(QStringLiteral("Current lesson screen"));
    topBar->addWidget(backButton);
    topBar->addWidget(lessonTitleLabel_);
    topBar->addStretch();

    progressLine_ = new QProgressBar(lessonPage_);
    progressLine_->setObjectName(QStringLiteral("lessonProgressLine"));
    progressLine_->setTextVisible(false);
    progressLine_->setFixedHeight(4);
    progressLine_->setRange(0, 100);
    progressLine_->setStyleSheet(theme::progressLineStyleSheet());
    progressLine_->setAccessibleName(QStringLiteral("Current screen progress"));

    lessonProgressLabel_ = new QLabel(lessonPage_);
    lessonProgressLabel_->setObjectName(QStringLiteral("lessonOverallProgressLabel"));
    lessonProgressLine_ = new QProgressBar(lessonPage_);
    lessonProgressLine_->setObjectName(QStringLiteral("lessonOverallProgressLine"));
    lessonProgressLine_->setTextVisible(false);
    lessonProgressLine_->setFixedHeight(4);
    lessonProgressLine_->setRange(0, 100);
    lessonProgressLine_->setStyleSheet(theme::progressLineStyleSheet());
    lessonProgressLine_->setAccessibleName(QStringLiteral("Overall lesson progress"));

    lessonGuidanceLabel_ = new typewriter::TypewriterLabel(QString(), lessonPage_);
    lessonGuidanceLabel_->setWordWrap(true);
    fingerGuidanceLabel_ = new typewriter::TypewriterLabel(QString(), lessonPage_);
    fingerGuidanceLabel_->setWordWrap(true);
    screenInstructionLabel_ = new typewriter::TypewriterLabel(QString(), lessonPage_);
    screenInstructionLabel_->setWordWrap(true);

    screenContentStack_ = new QStackedWidget(lessonPage_);
    instructionCard_ = new InstructionCard(screenContentStack_);
    instructionPanelLabel_ = instructionCard_->bodyLabel();
    resultCard_ = new ResultCard(screenContentStack_);
    typingWidget_ = new LiveTypingWidget(screenContentStack_);
    typingWidget_->setObjectName(QStringLiteral("lessonTypingWidget"));
    freeResponsePanel_ = new FreeResponsePanel(screenContentStack_);
    freeResponseEdit_ = freeResponsePanel_->edit();
    freeResponseCountLabel_ = freeResponsePanel_->countLabel();
    screenContentStack_->addWidget(instructionCard_);
    screenContentStack_->addWidget(typingWidget_);
    screenContentStack_->addWidget(freeResponsePanel_);
    screenContentStack_->addWidget(resultCard_);
    instructionPanelLabel_->setFocusPolicy(Qt::StrongFocus);
    instructionPanelLabel_->installEventFilter(this);
    timerLabel_ = new QLabel(lessonPage_);
    timerLabel_->setObjectName(QStringLiteral("lessonTimerLabel"));
    timerLabel_->setAccessibleName(QStringLiteral("Time remaining"));
    timerLabel_->setAlignment(Qt::AlignCenter);
    timerLabel_->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QLabel#lessonTimerLabel"), 10, 12));
    theme::setTextRole(timerLabel_, theme::TextRole::Heading);
    timerBar_ = new QProgressBar(lessonPage_);
    timerBar_->setObjectName(QStringLiteral("lessonTimerBar"));
    timerBar_->setTextVisible(false);
    timerBar_->setFixedHeight(6);
    timerBar_->setRange(0, 100);
    timerBar_->setStyleSheet(theme::progressLineStyleSheet());
    timerBar_->setAccessibleName(QStringLiteral("Time used"));
    setTimerShown(false);
    timedTestTimer_ = new QTimer(this);
    timedTestTimer_->setInterval(250);
    connect(timedTestTimer_, &QTimer::timeout, this, &TeachingView::tickTimedTest);
    connect(freeResponseEdit_, &QPlainTextEdit::textChanged, this, &TeachingView::updateFreeResponseState);
    // The writing box must not trap the keyboard: Tab leaves it (to Submit), and Ctrl+Enter submits from inside it.
    // Plain Enter still starts a new line, as in any text box.
    freeResponseEdit_->setTabChangesFocus(true);
    freeResponseEdit_->installEventFilter(this);
    keyboardPanel_ = new KeyboardPanel(lessonPage_);
    keyboardWidget_ = keyboardPanel_->keyboard();
    setKeyboardWanted(false);
    keyboardGuidanceLabel_ = new QLabel(lessonPage_);
    keyboardGuidanceLabel_->setObjectName(QStringLiteral("lessonKeyboardGuidance"));
    keyboardGuidanceLabel_->setAlignment(Qt::AlignCenter);
    keyboardGuidanceLabel_->setWordWrap(true);

    screenFeedbackLabel_ = new QLabel(lessonPage_);
    screenFeedbackLabel_->setWordWrap(true);
    screenFeedbackLabel_->setObjectName(QStringLiteral("lessonResultFeedback"));
    screenFeedbackLabel_->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QLabel"), 10, 12));

    auto *actions = new QHBoxLayout();
    pauseButton_ = new typewriter::TypewriterButton(QStringLiteral("Pause"), lessonPage_);
    pauseButton_->setObjectName(QStringLiteral("lessonPauseButton"));
    restartButton_ = new typewriter::TypewriterButton(QStringLiteral("Restart screen"), lessonPage_);
    restartButton_->setObjectName(QStringLiteral("lessonRestartButton"));
    continueButton_ = new typewriter::TypewriterButton(QStringLiteral("Continue"), lessonPage_);
    continueButton_->setObjectName(QStringLiteral("lessonContinueButton"));
    continueButton_->setDefault(true);
    theme::setPrimary(continueButton_);
    actions->addWidget(pauseButton_);
    actions->addWidget(restartButton_);
    actions->addStretch();
    actions->addWidget(continueButton_);

    // Centre: only what is being typed and the keyboard under it, the same width, so the eyes stay in one column.
    // Left: what to do. Right: how it is going.
    keyboardGuidanceLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    auto *leftSide = new QVBoxLayout();
    leftSide->addWidget(lessonGuidanceLabel_);
    leftSide->addWidget(fingerGuidanceLabel_);
    leftSide->addWidget(screenInstructionLabel_);
    leftSide->addStretch(1);
    auto *center = new QVBoxLayout();
    center->addWidget(screenContentStack_, 1);
    center->addWidget(keyboardPanel_, 0, Qt::AlignHCenter);
    auto *rightSide = new QVBoxLayout();
    rightSide->addWidget(timerLabel_);
    rightSide->addWidget(timerBar_);
    rightSide->addWidget(keyboardGuidanceLabel_);
    rightSide->addWidget(typingWidget_->statusPanel());
    rightSide->addWidget(screenFeedbackLabel_);
    rightSide->addStretch(1);
    typingWidget_->statusPanel()->setVisible(false);
    auto *body = new QHBoxLayout();
    body->setSpacing(theme::metrics::spacing * 2);
    body->addLayout(leftSide, 3);
    body->addLayout(center, 10);
    body->addLayout(rightSide, 3);

    // Each bar sits under the line that names it: the whole lesson first, then the screen in hand.
    layout->addLayout(topBar);
    layout->addWidget(lessonProgressLabel_);
    layout->addWidget(lessonProgressLine_);
    layout->addWidget(screenProgressLabel_);
    layout->addWidget(progressLine_);
    layout->addLayout(body, 1);
    layout->addLayout(actions);

    QWidget::setTabOrder(backButton, typingWidget_);
    QWidget::setTabOrder(typingWidget_, pauseButton_);
    QWidget::setTabOrder(pauseButton_, restartButton_);
    QWidget::setTabOrder(restartButton_, continueButton_);

    connect(backButton, &QPushButton::clicked, this, &TeachingView::requestReturnToCourseList);
    typewriter::animateOnShow(lessonPage_, {{lessonBack},
                                                 {typewriter::typed(pauseButton_), typewriter::typed(restartButton_),
                                                  typewriter::typed(continueButton_)}});
    connect(lessonList_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem *) { startSelectedLesson(); });
    lessonList_->installEventFilter(this);
    connect(typingWidget_, &LiveTypingWidget::attemptCompleted,
            this, &TeachingView::onTypingScreenCompleted);
    connect(typingWidget_, &LiveTypingWidget::attemptUpdated, this, [this]() {
        updateProgressIndicators();
        const char32_t expected = typingWidget_->currentExpected();
        keyboardWidget_->setTarget(expected);
        if (expected == 0) {
            keyboardGuidanceLabel_->setText(QStringLiteral("Passage complete"));
        } else {
            const auto& layout = application::KeyboardLayout::current();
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
    auto *layout = theme::centerInside(completionPage_);
    layout->addStretch();

    completionTitleLabel_ = new QLabel(completionPage_);
    theme::setTextRole(completionTitleLabel_, theme::TextRole::Title);
    completionTitleLabel_->setAlignment(Qt::AlignCenter);
    completionTitleLabel_->setWordWrap(true);  // long lesson titles wrap instead of being cut off

    completionStars_ = new StarsWidget(completionPage_);
    completionStars_->setObjectName(QStringLiteral("lessonCompletionStars"));

    completionReviewLabel_ = new QLabel(completionPage_);
    completionReviewLabel_->setWordWrap(true);
    completionReviewLabel_->setAlignment(Qt::AlignCenter);

    // The actions are stacked in one column of equal width, so large text sizes cannot push one out of the page.
    auto *actionsHost = new QWidget(completionPage_);
    actionsHost->setMaximumWidth(360);
    auto *actions = new QVBoxLayout(actionsHost);
    actions->setContentsMargins(0, 0, 0, 0);
    nextLessonButton_ = new typewriter::TypewriterButton(QStringLiteral("Next lesson"), completionPage_);
    nextLessonButton_->setObjectName(QStringLiteral("nextLessonButton"));
    nextLessonButton_->setAccessibleName(QStringLiteral("Start the next lesson"));
    theme::setPrimary(nextLessonButton_);
    auto *repeatButton = new typewriter::TypewriterButton(QStringLiteral("Repeat lesson"), completionPage_);
    repeatButton->setObjectName(QStringLiteral("repeatLessonButton"));
    auto *returnButton = new typewriter::TypewriterButton(QStringLiteral("Return to lessons"), completionPage_);
    returnButton->setObjectName(QStringLiteral("returnToLessonsButton"));
    repeatButton->setAccessibleName(QStringLiteral("Repeat this lesson"));
    returnButton->setAccessibleName(QStringLiteral("Return to the lesson list"));
    actions->addWidget(nextLessonButton_);
    actions->addWidget(repeatButton);
    actions->addWidget(returnButton);

    layout->addWidget(completionTitleLabel_);
    layout->addWidget(completionStars_, 0, Qt::AlignHCenter);
    layout->addWidget(completionReviewLabel_);
    layout->addWidget(actionsHost, 0, Qt::AlignHCenter);
    layout->addStretch();

    QWidget::setTabOrder(nextLessonButton_, repeatButton);
    QWidget::setTabOrder(repeatButton, returnButton);
    typewriter::animateOnShow(completionPage_, {{typewriter::typed(nextLessonButton_), repeatButton, returnButton}});

    connect(nextLessonButton_, &QPushButton::clicked, this, [this]() {
        returnToCourseList();  // selects the next lesson
        startSelectedLesson();
    });
    connect(repeatButton, &QPushButton::clicked, this, &TeachingView::repeatCurrentLesson);
    connect(returnButton, &QPushButton::clicked, this, &TeachingView::returnToCourseList);
}

void TeachingView::refreshForUser() {
    populateLessons();
}

void TeachingView::refreshForLayout() {
    // A lesson being worked through stays where it is: same lesson, same screen, now with the new layout's glyphs.
    // Only the screen's own typing starts again, since its text changed. A finished lesson has nothing to keep.
    std::string lessonId = runner_.currentLesson() ? runner_.currentLesson()->id : std::string();
    const bool inLesson = !lessonId.empty() && pages_->currentWidget() == lessonPage_ && !runner_.isFinished();
    if (!lessonId.empty() && !inLesson) {
        returnToCourseList();
        lessonId.clear();
    }
    lessons_->setLayout(application::KeyboardLayout::current());  // rebuilds the lessons the runner points into
    if (inLesson) {
        runner_.rebindLesson(lessonId);
    }
    keyboardPanel_->refreshLayout();
    populateLessons(selectedLessonId());
    if (inLesson && runner_.currentLesson()) {
        renderCurrentScreen();
        setFeedback(QStringLiteral("Keyboard layout changed: this screen has started again with the new layout."));
    }
}

void TeachingView::restoreFocus() {
    QWidget *page = pages_->currentWidget();
    if (page == coursePage_) {
        lessonList_->setFocus(Qt::OtherFocusReason);
    } else if (page == lessonPage_) {
        // A lesson paused for the keyboard settings waits at Resume; otherwise carry on where the screen needs you.
        QWidget *target = typingWidget_->isPaused() ? static_cast<QWidget *>(pauseButton_)
                          : continueButton_->isEnabled() ? static_cast<QWidget *>(continueButton_)
                                                         : static_cast<QWidget *>(typingWidget_);
        target->setFocus(Qt::OtherFocusReason);
    } else if (nextLessonButton_ && nextLessonButton_->isVisible() && nextLessonButton_->isEnabled()) {
        nextLessonButton_->setFocus(Qt::OtherFocusReason);  // the completion page
    } else if (auto *back = page->findChild<QPushButton *>(QStringLiteral("returnToLessonsButton"))) {
        back->setFocus(Qt::OtherFocusReason);
    }
}

void TeachingView::populateLessons(const std::string& selectedLessonId) {
    lessonList_->clear();
    int selectedRow = -1;
    int resumeRow = -1;  // the first lesson the learner can start and has not finished: where they left off
    std::string previousChapter;
    for (const domain::Lesson &lesson : runner_.availableLessons()) {
        const domain::UserProfile& profile = progressService_
                                                 ? progressService_->profile()
                                                 : emptyProfile();
        const domain::LessonProgress *progress = profile.lessonProgressFor(lesson.id);
        const bool unlocked = runner_.isLessonUnlocked(lesson.id, profile);
        const bool complete = progress && progress->completed;
        int stars = 0;
        QString state = QStringLiteral("Locked");
        if (complete) {
            stars = application::starsFor(progress->bestAccuracy, lesson.completion.minimumAccuracyPercent);
            state = QStringLiteral("Complete · %1 attempts · best %2% · %3 of 3 stars")
                        .arg(progress->attempts)
                        .arg(QString::number(progress->bestAccuracy, 'f', 0))
                        .arg(stars);
        } else if (unlocked) {
            state = QStringLiteral("Ready");
        }
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  ·  %2  —  %3")
                .arg(QString::number(lesson.order), QString::fromStdString(lesson.title), state),
            lessonList_);
        item->setData(Qt::UserRole, QString::fromStdString(lesson.id));
        item->setData(Qt::UserRole + 1, lessonKeysLabel(lesson.targetKeys));
        item->setData(LessonListDelegate::ChapterRole,
                      lesson.chapterId != previousChapter ? QString::fromStdString(lesson.chapterTitle) : QString());
        item->setData(LessonListDelegate::StateRole,
                      complete ? LessonListDelegate::Complete
                               : (unlocked ? LessonListDelegate::Ready : LessonListDelegate::Locked));
        item->setData(LessonListDelegate::StarsRole, stars);
        item->setData(LessonListDelegate::OrderRole, lesson.order);
        item->setData(LessonListDelegate::TitleRole, QString::fromStdString(lesson.title));
        QString detail = QStringLiteral("Keys: %1").arg(lessonKeysLabel(lesson.targetKeys));
        if (complete) {
            detail += QStringLiteral(" · best %1%").arg(QString::number(progress->bestAccuracy, 'f', 0));
        } else if (!unlocked) {
            detail += QStringLiteral(" · locked");
        }
        item->setData(LessonListDelegate::DetailRole, detail);
        previousChapter = lesson.chapterId;
        if (lesson.id == selectedLessonId) {
            selectedRow = lessonList_->row(item);
        }
        if (resumeRow < 0 && unlocked && !complete) {
            resumeRow = lessonList_->row(item);
        }
    }
    if (lessonList_->count() > 0) {
        lessonList_->setCurrentRow(selectedRow >= 0 ? selectedRow : (resumeRow >= 0 ? resumeRow : 0));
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
        progressSummary = QStringLiteral("%1 · best %2% · latest %3%")
                              .arg(progress->attempts == 1 ? QStringLiteral("Completed once")
                                                           : QStringLiteral("Completed %1 times").arg(progress->attempts))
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
    openStartedLesson();
}

void TeachingView::openStartedLesson() {
    // A lesson that is only personalized practice opens straight on the "upcoming feature" notice: its introduction
    // describes a session that does not exist yet.
    const domain::Lesson *lesson = runner_.currentLesson();
    if (lesson && isPersonalizedPracticeLesson(*lesson)) {
        while (runner_.currentScreen()->kind != domain::LessonScreenKind::PersonalizedPractice &&
               runner_.completeCurrentScreen() == application::ScreenTransition::Advanced) {
        }
    }
    pages_->setCurrentWidget(lessonPage_);
    renderCurrentScreen();
}

void TeachingView::returnToCourseList() {
    std::string selectionToRestore = selectedLessonId();
    if (!nextLessonId_.empty()) {
        selectionToRestore = nextLessonId_;  // just finished a lesson: offer the one it unlocked
    } else if (runner_.currentLesson()) {
        selectionToRestore = runner_.currentLesson()->id;
    } else if (!completedLessonId_.empty()) {
        selectionToRestore = completedLessonId_;
    }
    timedTestTimer_->stop();
    typingWidget_->setPaused(false);
    typingWidget_->setPrompt(QString());
    runner_.returnToCourseList();
    completedLessonId_.clear();
    nextLessonId_.clear();
    setFeedback(QString());
    pauseButton_->setText(QStringLiteral("Pause"));
    populateLessons(selectionToRestore);
    pages_->setCurrentWidget(coursePage_);
    lessonList_->setFocus(Qt::OtherFocusReason);
}

void TeachingView::requestReturnToCourseList() {
    const domain::Lesson *lesson = runner_.currentLesson();
    if (lesson && !runner_.isFinished()) {
        const auto &attempt = typingWidget_->attempt();
        // The upcoming-feature notice holds nothing to lose, even though the lesson opened on its second screen.
        const bool onNotice = runner_.currentScreen() &&
                              runner_.currentScreen()->kind == domain::LessonScreenKind::PersonalizedPractice;
        const bool hasProgress = !onNotice &&
                                 (runner_.currentScreenIndex() > 0 || runner_.completedTypingScreens() > 0 ||
                                  targetKeyFound_ ||
                                  (attempt && attempt->state() != domain::AttemptState::NotStarted));
        if (hasProgress && QMessageBox::question(
                               this, QStringLiteral("Leave this lesson?"),
                               QStringLiteral("Your progress in this lesson hasn't been saved. Leave and discard it?"),
                               QMessageBox::Discard | QMessageBox::Cancel,
                               QMessageBox::Cancel) != QMessageBox::Discard) {
            return;
        }
    }
    returnToCourseList();
}

void TeachingView::restartCurrentScreen() {
    if (!runner_.currentScreen() || !usesTypingWidget(runner_.currentScreen()->kind)) {
        return;
    }
    // Draw the screen afresh: after a result (passed or not) the passage, keyboard, timer and buttons all come back,
    // not only the attempt behind the result card.
    renderCurrentScreen();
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
    if (usesTypingWidget(screen->kind)) {
        if (!typingWidget_->attempt().has_value() || !typingWidget_->attempt()->isComplete()) {
            return;
        }
        accuracy = domain::ScoreCalculator::evaluate(*typingWidget_->attempt()).accuracy;
    } else if (screen->kind == domain::LessonScreenKind::FreeResponse) {
        if (countWords(freeResponseEdit_->toPlainText()) < screen->minimumWords) {
            return;
        }
    } else if (screen->kind == domain::LessonScreenKind::Instruction &&
               !screen->targetKey.empty() && !targetKeyFound_) {
        return;
    }
    timedTestTimer_->stop();

    const application::ScreenTransition transition = runner_.completeCurrentScreen(accuracy);
    switch (transition) {
        case application::ScreenTransition::Advanced:
            renderCurrentScreen();
            break;
        case application::ScreenTransition::RetryRequired:
            setFeedback(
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
    timedTestTimer_->stop();
    const domain::ScoreMetrics metrics = domain::ScoreCalculator::evaluate(*typingWidget_->attempt());
    const double threshold = lesson->completion.minimumAccuracyPercent;
    const domain::LessonScreen *screen = runner_.currentScreen();
    const bool gated = screen && screen->isAccuracyGated();
    const bool timed = screen && screen->kind == domain::LessonScreenKind::TimedTest;
    const bool passed = !gated || application::LessonRunner::meetsAccuracy(*lesson, metrics.accuracy);
    const int stars = passed ? application::starsFor(metrics.accuracy, gated ? threshold : 0.0) : 0;
    const int errors = static_cast<int>(metrics.incorrectCharacters);

    if (passed) {
        setFeedback(
            QStringLiteral("%4 · %1 WPM · %2% accuracy · %3 errors. Continue when you're ready.")
                .arg(QString::number(metrics.wpm, 'f', 1), QString::number(metrics.accuracy, 'f', 1))
                .arg(errors)
                .arg(screen && screen->kind == domain::LessonScreenKind::TimedTest ? QStringLiteral("Time's up")
                                                                                  : QStringLiteral("Screen complete")));
        continueButton_->setEnabled(true);
        const bool lastScreen = runner_.currentScreenIndex() + 1 == lesson->screens.size();
        continueButton_->setText(lastScreen ? QStringLiteral("Finish lesson") : QStringLiteral("Continue"));
        resultCard_->setResult(timed ? QStringLiteral("Typing Test Complete!") : QStringLiteral("Screen complete!"),
                               stars, metrics.wpm, metrics.accuracy, errors,
                               stars >= 3 ? QStringLiteral("Excellent! Press Enter to move on.")
                                          : QStringLiteral("Press Enter to move on."),
                               true);
    } else {
        setFeedback(
            QStringLiteral("You reached %1% accuracy with %2 errors. This screen needs %3%. Restart it and try again.")
                .arg(QString::number(metrics.accuracy, 'f', 1))
                .arg(errors)
                .arg(QString::number(threshold, 'f', 0)));
        continueButton_->setEnabled(false);
        resultCard_->setResult(QStringLiteral("Not quite yet"), 0, metrics.wpm, metrics.accuracy, errors,
                               QStringLiteral("This screen needs %1% accuracy. Press Restart screen to try again.")
                                   .arg(QString::number(threshold, 'f', 0)),
                               false);
    }
    pauseButton_->setEnabled(false);
    // The result replaces the passage; Enter moves on (or Restart retries), as on the original screens.
    keyboardWidget_->setTarget(0);
    // The result card says everything the side panels would repeat.
    typingWidget_->statusPanel()->setVisible(false);
    keyboardGuidanceLabel_->setVisible(false);
    screenFeedbackLabel_->setVisible(false);
    screenContentStack_->setCurrentWidget(resultCard_);
    (passed ? continueButton_ : restartButton_)->setFocus(Qt::OtherFocusReason);
}

void TeachingView::repeatCurrentLesson() {
    if (completedLessonId_.empty() || !runner_.startLesson(completedLessonId_)) {
        return;
    }
    nextLessonId_.clear();
    openStartedLesson();
}

void TeachingView::renderCurrentScreen() {
    const domain::Lesson *lesson = runner_.currentLesson();
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!lesson || !screen) {
        return;
    }
    timedTestTimer_->stop();
    setTimerShown(false);
    targetKeyFound_ = false;
    if (!usesTypingWidget(screen->kind)) {
        typingWidget_->setPaused(false);
        typingWidget_->setPresentation(domain::TypingPresentation::Text);
        typingWidget_->setPrompt(QString());
    }

    lessonTitleLabel_->setText(QString::fromStdString(lesson->title));
    screenProgressLabel_->setText(
        QStringLiteral("This screen: %1 of %2 · %3")
            .arg(runner_.currentScreenIndex() + 1)
            .arg(lesson->screens.size())
            .arg(screenKindLabel(screen->kind)));
    // The lesson's overview is read once, on its first screen; after that the side column holds only
    // what the current screen asks for. Every instruction types itself out when its screen appears.
    const bool firstScreen = runner_.currentScreenIndex() == 0;
    if (firstScreen) {
        lessonGuidanceLabel_->typeOut(QString::fromStdString(lesson->instruction));
    } else {
        lessonGuidanceLabel_->setFullText(QString::fromStdString(lesson->instruction));  // hidden: nothing to watch
    }
    lessonGuidanceLabel_->setVisible(firstScreen);
    fingerGuidanceLabel_->setVisible(firstScreen);
    keyboardWidget_->setLessonKeys(lesson->targetKeys);
    const QString fingerGuidance = QStringLiteral("Hand and finger guidance: %1")
                                       .arg(QString::fromStdString(lesson->fingerGuidance));
    if (firstScreen) {
        fingerGuidanceLabel_->typeOut(fingerGuidance);
    } else {
        fingerGuidanceLabel_->setFullText(fingerGuidance);
    }
    screenInstructionLabel_->typeOut(QString::fromStdString(screen->instruction));
    updateProgressIndicators();
    setFeedback(QString());

    pauseButton_->setEnabled(true);
    pauseButton_->setText(QStringLiteral("Pause"));  // a new or restarted screen is never paused
    const bool typed = usesTypingWidget(screen->kind);
    typingWidget_->statusPanel()->setVisible(typed);
    pauseButton_->setVisible(typed);
    restartButton_->setVisible(typed);
    continueButton_->setVisible(!typed);
    continueButton_->setEnabled(!typed);
    continueButton_->setText(QStringLiteral("Continue"));

    switch (screen->kind) {
        case domain::LessonScreenKind::Instruction:
            screenInstructionLabel_->setVisible(false);
            screenContentStack_->setCurrentWidget(instructionCard_);
            if (!screen->targetKey.empty()) {
                // Key-finding: the learner presses the named key to continue.
                const char32_t target = characterForKeyId(screen->targetKey, screen->targetShifted);
                setKeyboardWanted(true);
                keyboardGuidanceLabel_->setVisible(false);  // the card already names the key and finger
                keyboardWidget_->setTarget(target);
                const auto &layout = application::KeyboardLayout::current();
                const application::KeyInfo *keyInfo = layout.find(target);
                instructionCard_->showKeyFinding(
                    QString::fromStdString(screen->instruction), targetLabel(*screen),
                    keyInfo ? keyInfo->hand : application::Hand::Either,
                    keyInfo ? keyInfo->finger : application::Finger::Pinky,
                    QString::fromStdString(layout.fingerLabel(target)), keyInfo && layout.needsShift(target),
                    capLabel(*screen));
                keyboardGuidanceLabel_->setText(
                    QStringLiteral("Find the %1 key · %2")
                        .arg(targetLabel(*screen),
                             QString::fromStdString(layout.fingerLabel(target))));
                continueButton_->setEnabled(false);
                instructionPanelLabel_->setFocus(Qt::OtherFocusReason);
            } else {
                instructionCard_->showInfo(QString::fromStdString(screen->instruction),
                                           runner_.currentScreenIndex() == 0);
                setKeyboardWanted(false);
                keyboardGuidanceLabel_->setVisible(false);
                keyboardWidget_->setTarget(0);
                continueButton_->setFocus(Qt::OtherFocusReason);
            }
            break;
        case domain::LessonScreenKind::FreeResponse:
            setKeyboardWanted(false);
            keyboardGuidanceLabel_->setVisible(false);
            keyboardWidget_->setTarget(0);
            screenInstructionLabel_->setVisible(false);  // the prompt is the card at the top of the panel
            screenContentStack_->setCurrentWidget(freeResponsePanel_);
            freeResponsePanel_->setPrompt(QString::fromStdString(screen->instruction));
            freeResponseEdit_->clear();
            updateFreeResponseState();
            freeResponseEdit_->setFocus(Qt::OtherFocusReason);
            break;
        case domain::LessonScreenKind::PersonalizedPractice:
            // Not built yet. Continue stays available so a lesson that only holds this screen does not block the course.
            screenInstructionLabel_->setVisible(false);
            setKeyboardWanted(false);
            keyboardGuidanceLabel_->setVisible(false);
            keyboardWidget_->setTarget(0);
            instructionCard_->showInfo(
                QStringLiteral("Upcoming feature: keep waiting.\n\nPersonalized practice, built from the keys you miss, "
                               "is not ready yet. Press Continue to finish this lesson and move on."),
                false);
            screenContentStack_->setCurrentWidget(instructionCard_);
            continueButton_->setFocus(Qt::OtherFocusReason);
            break;
        case domain::LessonScreenKind::Typing:
        case domain::LessonScreenKind::TimedTest:
            if (screen->timeLimitSeconds > 0) {
                timerLabel_->setText(QStringLiteral("Time left: %1")
                                         .arg(formatSeconds(screen->timeLimitSeconds)));
                timerBar_->setValue(0);
                setTimerShown(true);
                timedTestTimer_->start();
            }
            setKeyboardWanted(true);
            keyboardGuidanceLabel_->setVisible(true);
            screenInstructionLabel_->setVisible(true);
            screenContentStack_->setCurrentWidget(typingWidget_);
            typingWidget_->setPresentation(screen->presentation);
            typingWidget_->setPrompt(QString::fromStdString(screen->text));
            keyboardWidget_->setTarget(typingWidget_->currentExpected());
            typingWidget_->setFocus(Qt::OtherFocusReason);
            continueButton_->setVisible(true);
            continueButton_->setEnabled(false);
            break;
        case domain::LessonScreenKind::Reflection:
            setKeyboardWanted(false);
            keyboardGuidanceLabel_->setVisible(false);
            keyboardWidget_->setTarget(0);
            screenInstructionLabel_->setVisible(false);
            instructionCard_->showReflection(QString::fromStdString(screen->instruction));
            screenContentStack_->setCurrentWidget(instructionCard_);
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
    completionStars_->setStars(application::starsFor(bestAccuracy, lesson->completion.minimumAccuracyPercent));
    if (!saveResult.ok) {
        savedProgress += QStringLiteral("\nProgress save warning: %1")
                             .arg(QString::fromStdString(saveResult.errorMessage));
    }
    completionTitleLabel_->setText(QStringLiteral("Lesson complete: %1")
                                       .arg(QString::fromStdString(lesson->title)));
    completionReviewLabel_->setText(
        QStringLiteral("You practiced %1.\n%2").arg(lessonKeysLabel(lesson->targetKeys), savedProgress));
    nextLessonId_.clear();
    const auto &lessons = runner_.availableLessons();
    for (std::size_t i = 0; i + 1 < lessons.size(); ++i) {
        if (lessons[i].id == lesson->id && runner_.isLessonUnlocked(lessons[i + 1].id, profile)) {
            nextLessonId_ = lessons[i + 1].id;
            break;
        }
    }
    nextLessonButton_->setVisible(!nextLessonId_.empty());
    pages_->setCurrentWidget(completionPage_);
    (nextLessonId_.empty() ? completionPage_->findChild<QPushButton *>(QStringLiteral("repeatLessonButton"))
                           : nextLessonButton_)
        ->setFocus(Qt::OtherFocusReason);
}

void TeachingView::tickTimedTest() {
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!screen || screen->timeLimitSeconds <= 0) {
        timedTestTimer_->stop();
        return;
    }
    const auto &attempt = typingWidget_->attempt();
    if (!attempt.has_value() || attempt->isComplete()) {
        timedTestTimer_->stop();
        return;
    }
    // The clock starts on the first keystroke and stops while the attempt is paused.
    const double elapsed = attempt->elapsedSeconds();
    const int remaining = screen->timeLimitSeconds - static_cast<int>(elapsed);
    timerLabel_->setText(QStringLiteral("Time left: %1").arg(formatSeconds(remaining)));
    timerBar_->setValue(std::min(100, static_cast<int>(elapsed * 100.0 / screen->timeLimitSeconds)));
    if (elapsed >= screen->timeLimitSeconds) {
        timedTestTimer_->stop();
        typingWidget_->finishNow();
    }
}

void TeachingView::updateFreeResponseState() {
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!screen || screen->kind != domain::LessonScreenKind::FreeResponse) {
        return;
    }
    const int words = countWords(freeResponseEdit_->toPlainText());
    const bool done = words >= screen->minimumWords;
    freeResponsePanel_->setProgress(words, screen->minimumWords);
    freeResponseCountLabel_->setText(
        QStringLiteral("%1 of %2 words%3")
            .arg(words)
            .arg(screen->minimumWords)
            .arg(done ? QStringLiteral(" · ready: press Ctrl+Enter to submit") : QString()));
    updateProgressIndicators();
    continueButton_->setVisible(true);
    continueButton_->setEnabled(done);
    continueButton_->setText(QStringLiteral("Submit"));
}

void TeachingView::updateProgressIndicators() {
    const domain::Lesson *lesson = runner_.currentLesson();
    const domain::LessonScreen *screen = runner_.currentScreen();
    if (!lesson || !screen) {
        return;
    }

    const int totalScreens = static_cast<int>(lesson->screens.size());
    const int completedScreens = static_cast<int>(runner_.currentScreenIndex());
    double screenFraction = 0.0;
    if (usesTypingWidget(screen->kind)) {
        const auto &attempt = typingWidget_->attempt();
        if (attempt && attempt->promptLength() > 0) {
            screenFraction = static_cast<double>(attempt->typedLength()) / attempt->promptLength();
        }
    } else if (screen->kind == domain::LessonScreenKind::Instruction && !screen->targetKey.empty()) {
        screenFraction = targetKeyFound_ ? 1.0 : 0.0;
    } else if (screen->kind == domain::LessonScreenKind::FreeResponse && screen->minimumWords > 0) {
        screenFraction = static_cast<double>(countWords(freeResponseEdit_->toPlainText())) / screen->minimumWords;
    }
    screenFraction = std::clamp(screenFraction, 0.0, 1.0);

    progressLine_->setValue(qRound(screenFraction * 100.0));
    const double lessonFraction = totalScreens > 0
        ? (completedScreens + screenFraction) / totalScreens
        : 0.0;
    lessonProgressLine_->setValue(qRound(lessonFraction * 100.0));

    const int remainingScreens = totalScreens - completedScreens;
    const QString progressText = QStringLiteral("Whole lesson: %1 / %2 screens complete · %3 remaining")
                                     .arg(completedScreens)
                                     .arg(totalScreens)
                                     .arg(remainingScreens);
    lessonProgressLabel_->setText(progressText);
    lessonProgressLine_->setAccessibleDescription(progressText);
}

void TeachingView::setFeedback(const QString &text) {
    // An empty card would show as an empty box, so the label only exists while it has something to say.
    screenFeedbackLabel_->setText(text);
    screenFeedbackLabel_->setVisible(!text.isEmpty());
}

void TeachingView::setTimerShown(bool shown) {
    timerLabel_->setVisible(shown);
    timerBar_->setVisible(shown);
}

bool TeachingView::keyboardFits() const {
    return height() >= theme::metrics::keyboardMinViewHeight && width() >= theme::metrics::keyboardMinViewWidth;
}

void TeachingView::setKeyboardWanted(bool wanted) {
    keyboardWanted_ = wanted;
    // The view owns keyboard visibility: show it only when there is room for readable keys.
    keyboardPanel_->setVisible(wanted && keyboardFits());
}

void TeachingView::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    keyboardPanel_->setVisible(keyboardWanted_ && keyboardFits());
}

bool TeachingView::eventFilter(QObject *watched, QEvent *event) {
    if (watched == lessonList_ && event->type() == QEvent::KeyPress &&
        pages_->currentWidget() == coursePage_) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            startSelectedLesson();
            return true;
        }
    }
    if (watched == freeResponseEdit_ && event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) &&
            (keyEvent->modifiers() & Qt::ControlModifier)) {
            if (continueButton_->isEnabled()) {
                continueCurrentScreen();
            }
            return true;  // never insert a line break for Ctrl+Enter
        }
    }
    if (watched == instructionPanelLabel_ && event->type() == QEvent::KeyPress) {
        const domain::LessonScreen *screen = runner_.currentScreen();
        if (screen && screen->kind == domain::LessonScreenKind::Instruction &&
            !screen->targetKey.empty() && !targetKeyFound_) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            // Only plain typing keys are judged; shortcuts and focus keys keep working.
            if ((keyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0 &&
                keyEvent->key() != Qt::Key_Escape && keyEvent->key() != Qt::Key_Backtab &&
                (keyEvent->key() != Qt::Key_Tab || screen->targetKey == "tab")) {
                if (!keyEvent->isAutoRepeat()) {  // a held key is one keystroke, not many
                    handleTargetKeyPress(keyEvent);
                }
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void TeachingView::handleTargetKeyPress(QKeyEvent *event) {
    const domain::LessonScreen *screen = runner_.currentScreen();
    char32_t typed = 0;
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        typed = U'\n';
    } else if (event->key() == Qt::Key_Tab) {
        typed = U'\t';
    } else if (!event->text().isEmpty()) {
        typed = event->text().toUcs4().first();
    }
    if (typed == 0 || (typed < 0x20U && typed != U'\n' && typed != U'\t')) {
        return;
    }
    const auto &layout = application::KeyboardLayout::current();
    const char32_t wanted = characterForKeyId(screen->targetKey, screen->targetShifted);
    const bool rightKey = layout.keyId(typed) == screen->targetKey;
    // A Shift character must be typed with Shift: the bare key is the right key but not yet the right character.
    if (rightKey && screen->targetShifted && typed != wanted) {
        keyboardWidget_->flashWrong(typed);
        setFeedback(QStringLiteral("Right key. Now hold Shift while you press it to type %1.").arg(targetLabel(*screen)));
        return;
    }
    if (rightKey) {
        targetKeyFound_ = true;
        updateProgressIndicators();
        instructionCard_->setFound(true);
        keyboardWidget_->flashPressed(typed);
        setFeedback(
            QStringLiteral("That's the %1 key. Continue when you're ready.").arg(targetLabel(*screen)));
        continueButton_->setEnabled(true);
        continueButton_->setFocus(Qt::OtherFocusReason);
    } else {
        keyboardWidget_->flashWrong(typed);
        setFeedback(
            QStringLiteral("Not quite. Look for the highlighted %1 key and try again.").arg(targetLabel(*screen)));
    }
}

}  // namespace typing::ui
