#pragma once

#include "application/ContentRepository.h"
#include "application/AdaptivePracticeGenerator.h"
#include "application/LessonRepository.h"
#include "application/ProgressService.h"
#include "domain/ScoreCalculator.h"

#include <QString>
#include <QWidget>

#include <memory>
#include <optional>
#include <string>

class QComboBox;
class QGroupBox;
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

/// Practice mode screen: category/difficulty selection, live scoring metrics,
/// live typing widget, completion summary, and local progress integration.
class PracticeView final : public QWidget {
    Q_OBJECT

public:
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
    [[nodiscard]] QString adaptiveDrillText() const;
    [[nodiscard]] bool isAdaptiveDrillVisible() const;
    [[nodiscard]] LiveTypingWidget *typingWidget() const noexcept { return typingWidget_; }

public slots:
    /// The active user changed: show their history and drop a drill that was chosen from the previous user's mistakes.
    void refreshForUser();
    /// The keyboard layout changed: the keyboard line names the new layout.
    void refreshForLayout();
    void requestBack();
    void loadNextPrompt();
    void restartPrompt();
    void recommendAdaptiveDrill();
    void startAdaptiveDrill();
    void dismissAdaptiveDrill();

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

private:
    [[nodiscard]] application::PracticeFilter currentFilter() const;
    void applyMetricsToLabels(const domain::ScoreMetrics &metrics);
    void refreshHistorySummary(const QString &saveWarning = {});
    void loadPrompt();
    [[nodiscard]] bool confirmDiscardCurrentAttempt(const QString &action);

    std::shared_ptr<application::ContentRepository> contentRepository_;
    std::shared_ptr<application::ProgressService> progressService_;
    std::shared_ptr<const application::LessonRepository> lessonRepository_;
    std::unique_ptr<application::AdaptivePracticeGenerator> adaptiveGenerator_;
    std::optional<application::AdaptiveDrill> pendingAdaptiveDrill_;
    std::string currentPromptId_;
    domain::ScoreMetrics lastMetrics_{};

    QComboBox *categoryCombo_ = nullptr;
    QComboBox *difficultyCombo_ = nullptr;
    int previousCategoryIndex_ = 0;
    int previousDifficultyIndex_ = 0;
    QLabel *promptMetaLabel_ = nullptr;
    QGroupBox *adaptiveDrillBox_ = nullptr;
    QPushButton *adaptiveToggleButton_ = nullptr;
    QLabel *adaptiveDrillLabel_ = nullptr;
    QPushButton *adaptiveRecommendButton_ = nullptr;
    QPushButton *adaptiveStartButton_ = nullptr;
    QPushButton *adaptiveDismissButton_ = nullptr;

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

    QLabel *historyLabel_ = nullptr;
    QPushButton *clearHistoryButton_ = nullptr;

    QPushButton *newPromptButton_ = nullptr;
    QPushButton *restartButton_ = nullptr;
    QPushButton *backButton_ = nullptr;
    QTimer *metricsTimer_ = nullptr;
};

}  // namespace typing::ui
