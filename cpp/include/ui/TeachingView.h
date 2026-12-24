#pragma once

#include "application/ExerciseGenerator.h"
#include "application/LessonLocalizer.h"
#include "application/LessonRunner.h"
#include "application/ProgressService.h"
#include "ui/TypewriterText.h"

#include <QWidget>

#include <memory>
#include <random>
#include <string>
#include <utility>

class QEvent;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QTimer;
class QPushButton;
class QProgressBar;
class QResizeEvent;
class QStackedWidget;

namespace typing::ui {

class LiveTypingWidget;
class KeyboardWidget;
class KeyboardPanel;
class InstructionCard;
class StarsWidget;
class ResultCard;
class FreeResponsePanel;

/// Course selection and guided screen flow for Teaching mode.
class TeachingView final : public QWidget {
    Q_OBJECT

public:
    explicit TeachingView(
        std::shared_ptr<const application::LessonRepository> lessonRepository,
        std::shared_ptr<application::ProgressService> progressService = nullptr,
        QWidget *parent = nullptr);

    [[nodiscard]] bool isCoursePageVisible() const;
    [[nodiscard]] bool isLessonPageVisible() const;
    [[nodiscard]] bool isCompletionPageVisible() const;
    [[nodiscard]] QString screenInstructionText() const;
    [[nodiscard]] QString fingerGuidanceText() const;
    [[nodiscard]] LiveTypingWidget *typingWidget() const noexcept { return typingWidget_; }
    [[nodiscard]] const application::LessonRunner &runner() const noexcept { return runner_; }

public slots:
    /// The active user changed: show their lessons and progress.
    void refreshForUser();
    /// Settings were saved: show which lessons are open now (see ProfilePreferences::unlockAllLessons), keeping the
    /// selection.
    void refreshLessonStates();
    /// The keyboard layout changed: show the lessons with the glyphs of the new layout, right where the learner is. A
    /// lesson in progress stays on its screen, which starts again with the new text.
    void refreshForLayout();
    /// Puts keyboard focus on what the page in view is for. For the window to call when it comes back to this view.
    void restoreFocus();
    void startSelectedLesson();
    void requestReturnToCourseList();
    void returnToCourseList();
    void restartCurrentScreen();
    void togglePause();

signals:
    void backRequested();
    /// The learner chose "All settings..." in the keyboard's quick settings. A lesson being typed is paused first.
    void settingsRequested();
    /// The learner picked a keyboard layout in the keyboard's quick settings. The window applies it, and the lesson on
    /// screen changes in place (see refreshForLayout).
    void layoutChosen(const QString &layoutId);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateSelectedLessonDetails();
    void continueCurrentScreen();
    void onTypingScreenCompleted();
    void repeatCurrentLesson();

private:
    /// Shows the lesson the runner has just started, on its first screen.
    void openStartedLesson();
    /// The passage for a personalized-practice screen and what to tell the learner about it: written around their
    /// weaknesses in the lesson's keys once there is enough evidence, the screen's built-in passage until then.
    [[nodiscard]] std::pair<std::string, QString> personalizedPassage(const domain::Lesson &lesson,
                                                                      const domain::LessonScreen &screen);
    /// Whether the view is large enough to show the keyboard at its one size.
    [[nodiscard]] bool keyboardFits() const;
    void setKeyboardWanted(bool wanted);
    void setTimerShown(bool shown);
    void setFeedback(const QString &text);
    void buildCoursePage();
    void buildLessonPage();
    void buildCompletionPage();
    void populateLessons(const std::string& selectedLessonId = {});
    void renderCurrentScreen();
    void showCompletionPage();
    void tickTimedTest();
    void updateFreeResponseState();
    void updateProgressIndicators();
    void handleTargetKeyPress(class QKeyEvent *event);
    [[nodiscard]] std::string selectedLessonId() const;

    bool keyboardWanted_ = false;
    std::shared_ptr<application::LayoutLessonRepository> lessons_;
    application::LessonRunner runner_;
    std::shared_ptr<application::ProgressService> progressService_;

    QStackedWidget *pages_ = nullptr;
    QWidget *coursePage_ = nullptr;
    QWidget *lessonPage_ = nullptr;
    QWidget *completionPage_ = nullptr;

    QListWidget *lessonList_ = nullptr;
    QLabel *courseDetailsLabel_ = nullptr;
    QPushButton *startButton_ = nullptr;

    QLabel *lessonTitleLabel_ = nullptr;
    QLabel *screenProgressLabel_ = nullptr;
    QLabel *lessonProgressLabel_ = nullptr;
    typewriter::TypewriterLabel *lessonGuidanceLabel_ = nullptr;
    typewriter::TypewriterLabel *fingerGuidanceLabel_ = nullptr;
    typewriter::TypewriterLabel *screenInstructionLabel_ = nullptr;
    QLabel *screenFeedbackLabel_ = nullptr;
    QStackedWidget *screenContentStack_ = nullptr;
    InstructionCard *instructionCard_ = nullptr;
    ResultCard *resultCard_ = nullptr;
    QLabel *instructionPanelLabel_ = nullptr;  ///< the card's sentence; receives the key in key-finding screens
    LiveTypingWidget *typingWidget_ = nullptr;
    KeyboardPanel *keyboardPanel_ = nullptr;
    KeyboardWidget *keyboardWidget_ = nullptr;
    QLabel *keyboardGuidanceLabel_ = nullptr;
    QLabel *timerLabel_ = nullptr;
    QProgressBar *timerBar_ = nullptr;
    FreeResponsePanel *freeResponsePanel_ = nullptr;
    QPlainTextEdit *freeResponseEdit_ = nullptr;
    QLabel *freeResponseCountLabel_ = nullptr;
    QTimer *timedTestTimer_ = nullptr;
    bool targetKeyFound_ = false;
    QProgressBar *progressLine_ = nullptr;
    QProgressBar *lessonProgressLine_ = nullptr;
    QPushButton *pauseButton_ = nullptr;
    QPushButton *restartButton_ = nullptr;
    QPushButton *continueButton_ = nullptr;

    QLabel *completionTitleLabel_ = nullptr;
    QLabel *completionReviewLabel_ = nullptr;
    StarsWidget *completionStars_ = nullptr;
    std::string completedLessonId_;
    std::string nextLessonId_;  ///< set on the completion page when the finished lesson unlocked another
    QPushButton *nextLessonButton_ = nullptr;
    application::ExerciseGenerator exercises_;
    std::mt19937 rng_{std::random_device{}()};
};

}  // namespace typing::ui
