#include "ui/TypingViews.h"

#include "ui/Theme.h"

#include <QEasingCurve>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace typing::ui {
namespace {

using domain::CharacterStatus;

constexpr int kQueueLetters = 4;  // letters shown above the current one
constexpr int kQueueWords = 3;
constexpr int kHistory = 8;       // recently typed letters shown under the ground line

QString glyphFor(char32_t c) {
    switch (c) {
        case U' ': return QString(QChar(0x2423));   // open box
        case U'\n': return QString(QChar(0x23CE));  // return symbol
        case U'\t': return QString(QChar(0x21E5));  // tab symbol
        default: return QString::fromUcs4(&c, 1);
    }
}

bool isBoundary(char32_t c) { return c == U' ' || c == U'\n'; }

}  // namespace

TypingCanvas::TypingCanvas(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("typingCanvas"));
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    fall_.setStartValue(0.0);
    fall_.setEndValue(1.0);
    fall_.setDuration(150);
    fall_.setEasingCurve(QEasingCurve::OutQuad);
    connect(&fall_, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
}

void TypingCanvas::setMode(domain::TypingPresentation mode) {
    if (mode_ == mode) {
        return;
    }
    mode_ = mode;
    anchor_ = -1;
    fall_.stop();
    setAccessibleName(mode == domain::TypingPresentation::Tiles          ? QStringLiteral("Typing tiles")
                      : mode == domain::TypingPresentation::FallingLetters ? QStringLiteral("Falling letters")
                      : mode == domain::TypingPresentation::FallingWords   ? QStringLiteral("Falling words")
                                                                           : QStringLiteral("Typing prompt"));
    updateGeometry();
    update();
}

void TypingCanvas::setAnimationsEnabled(bool enabled) {
    animationsEnabled_ = enabled;
    if (!enabled) {
        fall_.stop();
    }
}

void TypingCanvas::setState(const QString &prompt, const std::vector<CharacterStatus> &statuses,
                            bool showFeedback, bool highContrast, bool focused) {
    const QList<uint> ucs4 = prompt.toUcs4();
    chars_.assign(ucs4.begin(), ucs4.end());
    statuses_ = statuses;
    statuses_.resize(chars_.size(), CharacterStatus::Pending);
    showFeedback_ = showFeedback;
    highContrast_ = highContrast;
    focused_ = focused;

    cursor_ = static_cast<int>(chars_.size());
    for (std::size_t i = 0; i < statuses_.size(); ++i) {
        if (statuses_[i] == CharacterStatus::Current) {
            cursor_ = static_cast<int>(i);
            break;
        }
    }

    // A letter or word "falls" into place when the slot we are working on moves forward.
    int slot = cursor_;
    if (mode_ == domain::TypingPresentation::FallingWords) {
        const auto list = words();
        slot = static_cast<int>(list.size());
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (cursor_ <= list[i].last) {
                slot = static_cast<int>(i);
                break;
            }
        }
    }
    if (animationsEnabled_ && mode_ != domain::TypingPresentation::Tiles && anchor_ >= 0 && slot > anchor_) {
        fall_.stop();
        fall_.start();
    }
    anchor_ = slot;
    update();
}

QFont TypingCanvas::displayFont(qreal factor) const {
    QFont f = font();
    f.setStyleHint(QFont::Monospace);
    f.setPointSizeF(std::max(8.0, font().pointSizeF() * factor));
    return f;
}

int TypingCanvas::tileSide() const {
    return static_cast<int>(QFontMetrics(displayFont(1.7)).height() * 1.5);
}

QSize TypingCanvas::sizeHint() const {
    const int side = tileSide();
    switch (mode_) {
        case domain::TypingPresentation::Tiles: return {theme::metrics::columnWidth, side * 2 + 40};
        case domain::TypingPresentation::FallingLetters: return {theme::metrics::columnWidth, side * 4 + 60};
        case domain::TypingPresentation::FallingWords: return {theme::metrics::columnWidth, side * 4 + 40};
        default: return {theme::metrics::columnWidth, side * 2};
    }
}

QSize TypingCanvas::minimumSizeHint() const {
    const int side = tileSide();
    switch (mode_) {
        case domain::TypingPresentation::Tiles: return {200, side + 28};
        case domain::TypingPresentation::FallingLetters: return {200, static_cast<int>(side * 2.6) + 24};
        case domain::TypingPresentation::FallingWords: return {200, static_cast<int>(side * 2.6) + 24};
        default: return {200, side};
    }
}

std::vector<TypingCanvas::Word> TypingCanvas::words() const {
    std::vector<Word> out;
    int first = 0;
    for (int i = 0; i < length(); ++i) {
        if (isBoundary(chars_[static_cast<std::size_t>(i)]) || i == length() - 1) {
            out.push_back({first, i});
            first = i + 1;
        }
    }
    return out;
}

void TypingCanvas::paintTile(QPainter &painter, const QRectF &rect, int index, qreal scale, qreal opacity) const {
    const auto tokens = theme::fromPalette(palette(), highContrast_);
    const CharacterStatus status = showFeedback_ ? statuses_[static_cast<std::size_t>(index)] : CharacterStatus::Pending;
    const QPalette &pal = palette();

    QColor fill = tokens.card;
    QColor border = pal.color(QPalette::Mid);
    QColor text = tokens.pending;
    qreal borderWidth = 1.5;
    switch (status) {
        case CharacterStatus::Correct: border = tokens.correct; text = tokens.correct; borderWidth = 2; break;
        case CharacterStatus::Incorrect:
            fill = tokens.incorrectBackground; border = tokens.incorrect; text = tokens.incorrect; borderWidth = 2; break;
        case CharacterStatus::Current:
            fill = pal.color(QPalette::Highlight); border = pal.color(QPalette::Highlight);
            text = pal.color(QPalette::HighlightedText); borderWidth = 2.5; break;
        case CharacterStatus::Pending: break;
    }

    painter.save();
    painter.setOpacity(opacity);
    painter.setPen(QPen(border, borderWidth));
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, 10 * scale, 10 * scale);
    painter.setPen(text);
    painter.setFont(displayFont(1.7 * scale));
    QFont f = painter.font();
    f.setBold(status == CharacterStatus::Current || status == CharacterStatus::Correct);
    painter.setFont(f);
    painter.drawText(rect, Qt::AlignCenter, glyphFor(chars_[static_cast<std::size_t>(index)]));

    // Non-colour cues, drawn inside the tile.
    const qreal inset = rect.width() * 0.2;
    const qreal y = rect.bottom() - rect.height() * 0.14;
    if (status == CharacterStatus::Correct) {
        painter.setPen(QPen(text, 2));
        painter.drawLine(QPointF(rect.left() + inset, y), QPointF(rect.right() - inset, y));
    } else if (status == CharacterStatus::Incorrect) {
        painter.setPen(QPen(text, 2));
        painter.drawLine(QPointF(rect.left() + inset, rect.center().y()), QPointF(rect.right() - inset, rect.center().y()));
        painter.drawLine(QPointF(rect.right() - inset * 0.9, rect.top() + inset * 0.5),
                         QPointF(rect.right() - inset * 0.4, rect.top() + inset * 0.9));
        painter.drawLine(QPointF(rect.right() - inset * 0.4, rect.top() + inset * 0.5),
                         QPointF(rect.right() - inset * 0.9, rect.top() + inset * 0.9));
    } else if (status == CharacterStatus::Current) {
        QPen dashed(text, 2, Qt::DashLine);
        painter.setPen(dashed);
        painter.drawLine(QPointF(rect.left() + inset, y), QPointF(rect.right() - inset, y));
    }
    painter.restore();
}

void TypingCanvas::paintTiles(QPainter &painter, const QRect &area) const {
    if (chars_.empty()) {
        return;
    }
    const int side = tileSide();
    const int gap = std::max(6, side / 6);
    const int perRow = std::max(1, (area.width() + gap) / (side + gap));
    const int rows = (length() + perRow - 1) / perRow;
    const int visibleRows = std::max(1, (area.height() + gap) / (side + gap));
    const int cursorRow = std::min(cursor_, length() - 1) / perRow;
    const int firstRow = std::clamp(cursorRow - visibleRows / 2, 0, std::max(0, rows - visibleRows));
    const int shownRows = std::min(visibleRows, rows - firstRow);
    const int top = area.top() + (area.height() - (shownRows * side + (shownRows - 1) * gap)) / 2;

    for (int row = 0; row < shownRows; ++row) {
        const int start = (firstRow + row) * perRow;
        const int count = std::min(perRow, length() - start);
        const int rowWidth = count * side + (count - 1) * gap;
        const int left = area.left() + (area.width() - rowWidth) / 2;
        for (int i = 0; i < count; ++i) {
            paintTile(painter, QRectF(left + i * (side + gap), top + row * (side + gap), side, side), start + i, 1.0, 1.0);
        }
    }
}

void TypingCanvas::paintFallingLetters(QPainter &painter, const QRect &area) const {
    if (chars_.empty()) {
        return;
    }
    const auto tokens = theme::fromPalette(palette(), highContrast_);
    const int side = tileSide();
    const int small = static_cast<int>(side * 0.62);
    const int historyHeight = small + 10;
    const int slot = static_cast<int>(side * 1.18);
    const int groundY = area.bottom() - historyHeight;
    const qreal fall = (animationsEnabled_ && fall_.state() == QAbstractAnimation::Running)
                           ? (1.0 - fall_.currentValue().toReal()) * slot : 0.0;
    const int cx = area.center().x();

    // The ground the letters land on.
    painter.setPen(QPen(palette().color(QPalette::Mid), 2));
    painter.drawLine(area.left() + 16, groundY, area.right() - 16, groundY);

    for (int k = std::min(kQueueLetters, length() - 1 - cursor_); k >= 0; --k) {
        const int index = cursor_ + k;
        if (index >= length()) {
            continue;
        }
        const qreal y = groundY - 4 - side - k * slot - fall;
        if (y < area.top()) {
            continue;  // never draw a half-clipped letter
        }
        paintTile(painter, QRectF(cx - side / 2.0, y, side, side), index, 1.0, std::max(0.35, 1.0 - 0.18 * k));
    }

    // Recently typed letters, newest on the right, each keeping its correct/incorrect cue.
    const int from = std::max(0, cursor_ - kHistory);
    const int count = cursor_ - from;
    const int gap = 6;
    const int rowWidth = count * small + std::max(0, count - 1) * gap;
    const int left = cx - rowWidth / 2;
    for (int i = 0; i < count; ++i) {
        paintTile(painter, QRectF(left + i * (small + gap), groundY + 6, small, small), from + i, 0.62, 1.0);
    }
    if (cursor_ >= length()) {
        painter.setPen(tokens.pending);
        painter.setFont(displayFont(1.0));
        painter.drawText(QRect(area.left(), area.top(), area.width(), groundY - area.top()), Qt::AlignCenter,
                         tr("All letters landed"));
    }
}

void TypingCanvas::paintFallingWords(QPainter &painter, const QRect &area) const {
    if (chars_.empty()) {
        return;
    }
    const auto tokens = theme::fromPalette(palette(), highContrast_);
    const QPalette &pal = palette();
    const auto list = words();
    int current = static_cast<int>(list.size()) - 1;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (cursor_ <= list[i].last) {
            current = static_cast<int>(i);
            break;
        }
    }
    const int rowHeight = static_cast<int>(tileSide() * 1.05);
    const qreal fall = (animationsEnabled_ && fall_.state() == QAbstractAnimation::Running)
                           ? (1.0 - fall_.currentValue().toReal()) * rowHeight : 0.0;
    const int baseY = area.bottom() - rowHeight;

    for (int k = std::min(kQueueWords, static_cast<int>(list.size()) - 1 - current); k >= 0; --k) {
        const Word &w = list[static_cast<std::size_t>(current + k)];
        const qreal y = baseY - k * rowHeight - fall;
        if (y < area.top()) {
            continue;
        }
        const qreal factor = k == 0 ? 1.9 : 1.4;
        const QFont f = displayFont(factor);
        const QFontMetrics fm(f);
        int width = 0;
        for (int i = w.first; i <= w.last; ++i) {
            width += fm.horizontalAdvance(glyphFor(chars_[static_cast<std::size_t>(i)]));
        }
        painter.save();
        painter.setOpacity(k == 0 ? 1.0 : std::max(0.35, 0.85 - 0.2 * k));
        painter.setFont(f);

        // The platform the word stands on.
        const QRectF platform(area.center().x() - width / 2.0 - 10, y + rowHeight - 6, width + 20, 5);
        painter.setPen(Qt::NoPen);
        painter.setBrush(k == 0 ? pal.color(QPalette::Highlight) : pal.color(QPalette::Mid));
        painter.drawRoundedRect(platform, 2.5, 2.5);

        qreal x = area.center().x() - width / 2.0;
        const qreal baseline = y + rowHeight - 12 - fm.descent();
        for (int i = w.first; i <= w.last; ++i) {
            const QString g = glyphFor(chars_[static_cast<std::size_t>(i)]);
            const int adv = fm.horizontalAdvance(g);
            const CharacterStatus status = showFeedback_ ? statuses_[static_cast<std::size_t>(i)] : CharacterStatus::Pending;
            const QRectF cell(x, baseline - fm.ascent(), adv, fm.height());
            QColor color = tokens.pending;
            QFont cf = f;
            switch (status) {
                case CharacterStatus::Correct: color = tokens.correct; cf.setBold(true); cf.setUnderline(true); break;
                case CharacterStatus::Incorrect:
                    painter.fillRect(cell, tokens.incorrectBackground);
                    color = tokens.incorrect; cf.setStrikeOut(true); cf.setUnderline(true); break;
                case CharacterStatus::Current:
                    painter.fillRect(cell, pal.color(QPalette::Highlight));
                    color = pal.color(QPalette::HighlightedText); cf.setBold(true); break;
                case CharacterStatus::Pending: color = k == 0 ? pal.color(QPalette::Text) : tokens.pending; break;
            }
            painter.setFont(cf);
            painter.setPen(color);
            painter.drawText(cell, Qt::AlignCenter, g);
            if (status == CharacterStatus::Current) {
                painter.setPen(QPen(color, 2, Qt::DashLine));
                painter.drawLine(QPointF(cell.left() + 2, cell.bottom() - 2), QPointF(cell.right() - 2, cell.bottom() - 2));
            }
            x += adv;
        }
        painter.restore();
    }
    if (cursor_ >= length()) {
        painter.setPen(tokens.pending);
        painter.setFont(displayFont(1.0));
        painter.drawText(area, Qt::AlignCenter, tr("All words landed"));
    }
}

void TypingCanvas::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette &pal = palette();

    // Same frame as the text view: the border carries the focus state.
    const QRectF frame = QRectF(rect()).adjusted(1, 1, -1, -1);
    painter.setPen(QPen(focused_ ? pal.color(QPalette::Highlight) : pal.color(QPalette::Mid), 2));
    painter.setBrush(pal.color(QPalette::Base));
    painter.drawRoundedRect(frame, theme::metrics::cardRadius, theme::metrics::cardRadius);

    const QRect area = rect().adjusted(14, 12, -14, -12);
    painter.setClipRect(area.adjusted(-6, -6, 6, 6));
    switch (mode_) {
        case domain::TypingPresentation::Tiles: paintTiles(painter, area); break;
        case domain::TypingPresentation::FallingLetters: paintFallingLetters(painter, area); break;
        case domain::TypingPresentation::FallingWords: paintFallingWords(painter, area); break;
        case domain::TypingPresentation::Text: break;
    }
}

}  // namespace typing::ui
