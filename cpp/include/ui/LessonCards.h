#pragma once

#include "application/KeyboardLayout.h"
#include "ui/TypewriterText.h"

#include <QString>
#include <QWidget>

class QFrame;
class QHBoxLayout;
class QLabel;
class QVBoxLayout;
class QPlainTextEdit;
class QProgressBar;

namespace typing::ui {

/// The laptop helper from the info screens: a small drawn face that can look happy, thoughtful or cheerful.
class MascotWidget final : public QWidget {
    Q_OBJECT

public:
    enum class Mood { Happy, Thinking, Cheering };
    explicit MascotWidget(QWidget *parent = nullptr);
    void setMood(Mood mood);
    [[nodiscard]] Mood mood() const noexcept { return mood_; }
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Mood mood_ = Mood::Happy;
};

/// Both hands from above. Fingers carry the home-row letters; one finger (or both thumbs) can be raised and
/// outlined to show which one to use. The raise and outline mean the highlight never depends on colour alone.
class HandsWidget final : public QWidget {
    Q_OBJECT

public:
    explicit HandsWidget(QWidget *parent = nullptr);
    /// Highlights one finger. Hand::Either raises the matching finger on both hands (the thumbs for Space).
    void setHighlight(application::Hand hand, application::Finger finger);
    void clearHighlight();
    [[nodiscard]] bool hasHighlight() const noexcept { return highlighted_; }
    [[nodiscard]] application::Hand highlightedHand() const noexcept { return hand_; }
    [[nodiscard]] application::Finger highlightedFinger() const noexcept { return finger_; }
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool highlighted_ = false;
    application::Hand hand_ = application::Hand::Either;
    application::Finger finger_ = application::Finger::Index;
};

/// The screens that carry a message rather than typing: an info screen (mascot and one sentence), a key-finding
/// screen ("Use your <finger> to: Type the X key", the key as a large cap and the hands) and a reflection.
/// bodyLabel() is the sentence; the owner makes it focusable to receive the pressed key.
class InstructionCard final : public QWidget {
    Q_OBJECT

public:
    enum class Mode { Info, KeyFinding, Reflection };

    explicit InstructionCard(QWidget *parent = nullptr);

    void showInfo(const QString &text, bool showHands);
    /// `keyLabel` names the key in the headline ("J", "apostrophe (')"); `capLabel`, when given, is what the big cap
    /// shows instead (the printed symbol, "'"). `hand`/`finger` say which finger presses it.
    void showKeyFinding(const QString &text, const QString &keyLabel, application::Hand hand,
                        application::Finger finger, const QString &fingerPhrase, bool needsShift,
                        const QString &capLabel = {});
    void showReflection(const QString &text);
    void setFound(bool found);

    [[nodiscard]] Mode mode() const noexcept { return mode_; }
    [[nodiscard]] QLabel *bodyLabel() const noexcept { return body_; }
    [[nodiscard]] HandsWidget *hands() const noexcept { return hands_; }
    [[nodiscard]] MascotWidget *mascot() const noexcept { return mascot_; }
    [[nodiscard]] bool isFound() const noexcept { return found_; }

private:
    void placeBubble(bool besideMascot);
    Mode mode_ = Mode::Info;
    bool found_ = false;
    QString keyLabel_;
    bool needsShift_ = false;
    MascotWidget *mascot_ = nullptr;
    typewriter::TypewriterLabel *lead_ = nullptr;      ///< "Use your right index finger to:"
    typewriter::TypewriterLabel *headline_ = nullptr;  ///< "Type the J key"
    typewriter::TypewriterLabel *body_ = nullptr;      ///< the sentence from the lesson
    typewriter::TypewriterLabel *status_ = nullptr;    ///< "Press the key" / "Found it"
    QFrame *bubble_ = nullptr;
    QVBoxLayout *layout_ = nullptr;
    QHBoxLayout *top_ = nullptr;
    QVBoxLayout *wordsLayout_ = nullptr;
    QWidget *capHost_ = nullptr;
    class BigKeyCap *cap_ = nullptr;
    HandsWidget *hands_ = nullptr;
};

/// Stars drawn as filled or outlined shapes. The count is also the accessible name.
class StarsWidget final : public QWidget {
    Q_OBJECT

public:
    explicit StarsWidget(QWidget *parent = nullptr);
    void setStars(int stars);
    [[nodiscard]] int stars() const noexcept { return stars_; }
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int stars_ = 0;
};

/// The end-of-screen result: stars, speed, accuracy, errors and a one-line message.
class ResultCard final : public QWidget {
    Q_OBJECT

public:
    explicit ResultCard(QWidget *parent = nullptr);
    void setResult(const QString &title, int stars, double wpm, double accuracy, int errors, const QString &message,
                   bool passed);
    [[nodiscard]] QString titleText() const;
    [[nodiscard]] int stars() const noexcept;
    [[nodiscard]] bool passed() const noexcept { return passed_; }

private:
    QLabel *title_ = nullptr;
    StarsWidget *stars_ = nullptr;
    QLabel *wpm_ = nullptr;
    QLabel *accuracy_ = nullptr;
    QLabel *errors_ = nullptr;
    QLabel *message_ = nullptr;
    MascotWidget *mascot_ = nullptr;
    bool passed_ = false;
};

/// A writing screen: the prompt as a card, the answer box, and a word counter that fills toward the minimum.
class FreeResponsePanel final : public QWidget {
    Q_OBJECT

public:
    explicit FreeResponsePanel(QWidget *parent = nullptr);
    void setPrompt(const QString &prompt);
    void setProgress(int words, int minimumWords);
    [[nodiscard]] QPlainTextEdit *edit() const noexcept { return edit_; }
    [[nodiscard]] QLabel *countLabel() const noexcept { return count_; }
    [[nodiscard]] QProgressBar *bar() const noexcept { return bar_; }
    [[nodiscard]] QLabel *promptLabel() const noexcept { return prompt_; }

private:
    typewriter::TypewriterLabel *prompt_ = nullptr;
    QPlainTextEdit *edit_ = nullptr;
    QProgressBar *bar_ = nullptr;
    QLabel *count_ = nullptr;
};

}  // namespace typing::ui
