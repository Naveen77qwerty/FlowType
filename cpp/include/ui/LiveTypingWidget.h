#pragma once

#include "domain/Attempt.h"
#include "domain/Lesson.h"

#include <QColor>
#include <QString>
#include <QWidget>

#include <optional>

class QFocusEvent;
class QInputMethodEvent;
class QKeyEvent;
class QLabel;
class QTimer;
class QTextEdit;

namespace typing::ui {
class TypingCanvas;
}

namespace typing::ui {

/// Focusable widget that captures keyboard and IME input event-by-event,
/// updates a domain::Attempt immediately, and renders per-character status
/// using both color and typographic cues (underline, weight, highlight).
class LiveTypingWidget final : public QWidget {
    Q_OBJECT

public:
    explicit LiveTypingWidget(QWidget *parent = nullptr);

    /// Starts a fresh attempt for the given UTF-8 prompt.
    /// Does nothing and clears state if prompt is empty.
    void setPrompt(const QString &promptText);

    /// Resets the current prompt to a fresh unstarted attempt.
    void restart();

    /// Temporarily stops input and freezes attempt time. Resuming retains typed input.
    void setPaused(bool paused);

    /// Ends the attempt now (for example when a timed test runs out). Scores what was typed.
    void finishNow();

    /// Chooses how the passage is drawn. Typing, scoring and key handling are identical for every presentation.
    void setPresentation(domain::TypingPresentation presentation);
    [[nodiscard]] domain::TypingPresentation presentation() const noexcept { return presentation_; }
    /// Turns presentation motion off (tests, reduced motion).
    void setAnimationsEnabled(bool enabled);

    void setAccessibilityPreferences(bool showCharacterFeedback, bool soundEnabled, bool highContrast);

    [[nodiscard]] bool isPaused() const noexcept { return inputPaused_; }

    [[nodiscard]] const std::optional<domain::Attempt> &attempt() const noexcept {
        return attempt_;
    }

    [[nodiscard]] QString lastNotice() const;

    /// The status line and the legend. A host may move this panel beside the passage (the lesson screen puts it
    /// in a side column); by default it sits under the passage.
    [[nodiscard]] QWidget *statusPanel() const noexcept { return statusPanel_; }
    [[nodiscard]] char32_t currentExpected() const noexcept;

signals:
    void attemptUpdated();
    void attemptCompleted();
    void keyJudged(char32_t typed, char32_t expected, bool correct);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    /// Qt turns Tab into a focus change before keyPressEvent runs; keep it as typed input when the passage expects it.
    bool focusNextPrevChild(bool next) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    [[nodiscard]] QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void renderPrompt();
    void updateStatusBanner(const QString &notice = {});
    void applyCommittedText(const QString &text);
    void pauseIfIdle();

    QTextEdit *promptDisplay_ = nullptr;
    TypingCanvas *canvas_ = nullptr;
    domain::TypingPresentation presentation_ = domain::TypingPresentation::Text;
    QWidget *statusPanel_ = nullptr;
    QLabel *statusBanner_ = nullptr;
    QLabel *statusLegendLabel_ = nullptr;
    QTimer *idlePauseTimer_ = nullptr;
    QString currentPrompt_;
    std::optional<domain::Attempt> attempt_;
    bool inputPaused_ = false;
    bool idlePaused_ = false;
    bool showCharacterFeedback_ = true;
    bool soundEnabled_ = false;
    bool highContrast_ = false;
    QString lastInputNotice_;
};

}  // namespace typing::ui
