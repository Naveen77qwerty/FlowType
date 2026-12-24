#pragma once

#include "application/ContentRepository.h"
#include "application/AdaptivePracticeGenerator.h"
#include "application/LessonRepository.h"
#include "application/ProgressService.h"
#include "application/SentenceGenerator.h"
#include "domain/ScoreCalculator.h"

#include <QString>
#include <QWidget>

#include <memory>
#include <optional>
#include <string>

class QComboBox;
class QGroupBox;
class QHBoxLayout;
class QHideEvent;
class QShowEvent;
class QLabel;
class QPushButton;
class QResizeEvent;
class QTimer;

namespace typing::ui {

class LiveTypingWidget;
class KeyboardWidget;
class KeyboardPanel;

/// Practice mode screen: what to type (fresh sentences, classic passages or a drill on the learner's weak spots),
/// live scoring metrics, the live typing widget, a completion summary, and local progress integration.
class PracticeView final : public QWidget {
    Q_OBJECT

public:
    /// Where the passages come from.
    enum class Source {
        /// New sentences written for every passage (SentenceGenerator), by topic and level. The default.
        Sentences,
        /// The hand-written passages of the content repository.
        Classic,
        /// A drill written around the learner's weakest keys and letter pairs, with why each was chosen.
        WeakSpots,
    };

    explicit PracticeView(
        std::shared_ptr<application::ContentRepository> contentRepository,
        std::shared_ptr<application::ProgressService> progressService = nullptr,
        std::shared_ptr<const application::LessonRepository> lessonRepository = nullptr,
        QWidget *parent = nullptr);

    void focusTypingArea();

    [[nodiscard]] const domain::ScoreMetrics &lastMetrics() const noexcept { return lastMetrics_; }
    [[nodiscard]] bool isSummaryVisible() const;
    [[nodiscard]] QString wpmText() const;
    [[nodiscard]] QString accuracyText() const;
    [[nodiscard]] QString errorsText() const;
    [[nodiscard]] QString timeText() const;
    [[nodiscard]] QString summaryText() const;
    [[nodiscard]] QString historyText() const;
    /// The "Why this drill" card as plain text: each focus target, its evidence and a tip.
    [[nodiscard]] QString adaptiveDrillText() const;
    [[nodiscard]] bool isAdaptiveDrillVisible() const;
    [[nodiscard]] Source source() const noexcept { return source_; }
    [[nodiscard]] LiveTypingWidget *typingWidget() const noexcept { return typingWidget_; }

public slots:
    /// The active user changed: show their history and drop a drill that was chosen from the previous user's mistakes.
    void refreshForUser();
    /// The keyboard layout changed: the keyboard line names the new layout.
    void refreshForLayout();
    void requestBack();
    void loadNextPrompt();
    void restartPrompt();
    /// Switches where passages come from and loads one (asking first if a passage is half typed).
    void setSource(Source source);

signals:
    void backRequested();
    /// The learner chose "All settings..." in the keyboard's quick settings. A passage in progress is paused until
    /// this view is shown again.
    void settingsRequested();
    /// The learner picked a keyboard layout in the keyboard's quick settings. The passage carries on.
    void layoutChosen(const QString &layoutId);

protected:
    void hideEvent(QHideEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onAttemptUpdated();
    void onAttemptCompleted();
    void refreshLiveMetrics();
    void onClearHistoryClicked();
    void onCategoryChanged(int index);
    void onDifficultyChanged(int index);
    void onSourceChanged(int index);

private:
    [[nodiscard]] application::PracticeFilter currentFilter() const;
    void applyMetricsToLabels(const domain::ScoreMetrics &metrics);
    void refreshHistorySummary(const QString &saveWarning = {});
    void loadPrompt();
    void loadWeakSpotsDrill();
    void showPrompt(const domain::PracticePrompt &prompt, const QString &meta);
    /// Puts a chip per focus target of the active drill over the passage, the clearest weakness first and shown; with
    /// no coached drill, clears them.
    void showFocus();
    /// Shows what was found and how to work on it for the focus target at this place among the chips.
    void selectFocus(std::size_t place);
    /// After a run, each focus target's chip and card say how it went; with no run, they go back to why it is one.
    void showFocusOutcomes(const domain::AttemptObservations *run);
    /// Fills the topic list for the current source, keeping the chosen topic when it is still offered.
    void fillTopics();
    [[nodiscard]] std::vector<std::string> learnedKeys() const;
    [[nodiscard]] bool confirmDiscardCurrentAttempt(const QString &action);

    std::shared_ptr<application::ContentRepository> contentRepository_;
    std::shared_ptr<application::ProgressService> progressService_;
    std::shared_ptr<const application::LessonRepository> lessonRepository_;
    std::unique_ptr<application::AdaptivePracticeGenerator> adaptiveGenerator_;
    application::SentenceGenerator sentences_;
    Source source_ = Source::Sentences;
    /// The weak-spots drill being typed, kept to compare each focus target with how it went.
    std::optional<application::AdaptiveDrill> activeDrill_;
    std::string currentPromptId_;
    domain::ScoreMetrics lastMetrics_{};

    QComboBox *sourceCombo_ = nullptr;
    QComboBox *categoryCombo_ = nullptr;
    QComboBox *difficultyCombo_ = nullptr;
    QWidget *categoryLabel_ = nullptr;
    QWidget *difficultyLabel_ = nullptr;
    int previousSourceIndex_ = 0;
    int previousCategoryIndex_ = 0;
    int previousDifficultyIndex_ = 0;
    QLabel *promptMetaLabel_ = nullptr;
    QGroupBox *adaptiveDrillBox_ = nullptr;
    QLabel *adaptiveDrillLabel_ = nullptr;
    QHBoxLayout *focusChipRow_ = nullptr;
    QLabel *focusDetailLabel_ = nullptr;
    std::vector<QPushButton *> focusChips_;
    /// For each chip, in order, its index in the active drill's focus and insights.
    std::vector<std::size_t> focusOrder_;
    std::size_t focusShown_ = 0;
    /// After a run, by index in the focus: how each target went, in a line and in a few words ("" if not typed).
    std::vector<std::string> focusOutcomes_;
    std::vector<std::string> focusOutcomeLabels_;

    QLabel *wpmLabel_ = nullptr;
    QLabel *accuracyLabel_ = nullptr;
    QLabel *errorsLabel_ = nullptr;
    QLabel *timeLabel_ = nullptr;

    LiveTypingWidget *typingWidget_ = nullptr;
    KeyboardPanel *keyboardPanel_ = nullptr;
    KeyboardWidget *keyboardWidget_ = nullptr;
    bool pausedForSettings_ = false;
    QLabel *keyboardGuidanceLabel_ = nullptr;

    QGroupBox *summaryBox_ = nullptr;
    QLabel *summaryLabel_ = nullptr;
    QPushButton *summaryRetryButton_ = nullptr;
    QPushButton *summaryNewPromptButton_ = nullptr;
    QPushButton *summaryWeakSpotsButton_ = nullptr;

    QLabel *historyLabel_ = nullptr;
    QPushButton *clearHistoryButton_ = nullptr;

    QPushButton *newPromptButton_ = nullptr;
    QPushButton *restartButton_ = nullptr;
    QPushButton *backButton_ = nullptr;
    QTimer *metricsTimer_ = nullptr;
};

}  // namespace typing::ui
