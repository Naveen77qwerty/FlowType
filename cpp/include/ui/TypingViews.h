#pragma once

#include "domain/CharacterStatus.h"
#include "domain/Lesson.h"

#include <QString>
#include <QVariantAnimation>
#include <QWidget>

#include <vector>

namespace typing::ui {

/// Master switch for presentation motion. Tests and a future "reduce motion" setting can turn it off per widget too.
inline constexpr bool kAnimationsEnabled = true;

/// Draws the passage as tiles, falling letters or falling words. It holds no typing state of its own: the owner
/// pushes the prompt and the per-character statuses of the one domain::Attempt, so scoring never depends on the
/// presentation. Every status has a non-colour cue (underline, strike-through and a cross, a dashed underline).
class TypingCanvas final : public QWidget {
    Q_OBJECT

public:
    explicit TypingCanvas(QWidget *parent = nullptr);

    void setMode(domain::TypingPresentation mode);
    [[nodiscard]] domain::TypingPresentation mode() const noexcept { return mode_; }

    void setState(const QString &prompt, const std::vector<domain::CharacterStatus> &statuses,
                  bool showFeedback, bool highContrast, bool focused);
    void setAnimationsEnabled(bool enabled);

    /// Code-point index of the next character to type, or the prompt length when finished.
    [[nodiscard]] int cursorIndex() const noexcept { return cursor_; }
    /// Number of code points in the prompt.
    [[nodiscard]] int length() const noexcept { return static_cast<int>(chars_.size()); }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Word {
        int first = 0;
        int last = 0;  ///< inclusive; includes the trailing space or Enter
    };

    [[nodiscard]] QFont displayFont(qreal factor) const;
    [[nodiscard]] int tileSide() const;
    [[nodiscard]] std::vector<Word> words() const;
    void paintTiles(class QPainter &painter, const QRect &area) const;
    void paintFallingLetters(class QPainter &painter, const QRect &area) const;
    void paintFallingWords(class QPainter &painter, const QRect &area) const;
    void paintTile(class QPainter &painter, const QRectF &rect, int index, qreal scale, qreal opacity) const;

    domain::TypingPresentation mode_ = domain::TypingPresentation::Text;
    std::vector<char32_t> chars_;
    std::vector<domain::CharacterStatus> statuses_;
    int cursor_ = 0;
    int anchor_ = -1;  ///< last slot (letter index or word index) used to detect "something just fell"
    bool showFeedback_ = true;
    bool highContrast_ = false;
    bool focused_ = false;
    bool animationsEnabled_ = kAnimationsEnabled;
    QVariantAnimation fall_;
};

}  // namespace typing::ui
