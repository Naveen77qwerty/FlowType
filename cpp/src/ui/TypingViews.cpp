#include "ui/TypingViews.h"

#include "ui/KeyboardWidget.h"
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

/// The little climbing robot of the word game, drawn inside `box`.
void paintRobot(QPainter &painter, const QRectF &box, const QPalette &pal, const theme::Tokens &tokens) {
    painter.save();
    painter.translate(box.topLeft());
    painter.scale(box.width() / 100.0, box.height() / 100.0);
    painter.setPen(QPen(tokens.target, 4));
    painter.setBrush(tokens.card);
    painter.drawLine(QPointF(50, 16), QPointF(50, 6));  // antenna
    painter.setBrush(tokens.target);
    painter.drawEllipse(QPointF(50, 5), 4, 4);
    painter.setBrush(tokens.card);
    painter.drawRoundedRect(QRectF(26, 16, 48, 34), 10, 10);  // head
    painter.setBrush(tokens.target);
    painter.drawRoundedRect(QRectF(16, 50, 68, 34), 8, 8);  // body
    painter.setPen(Qt::NoPen);
    painter.setBrush(pal.color(QPalette::Mid));
    painter.drawRoundedRect(QRectF(28, 84, 14, 12), 3, 3);  // feet
    painter.drawRoundedRect(QRectF(58, 84, 14, 12), 3, 3);
    painter.setBrush(tokens.dark ? Qt::black : Qt::white);
    painter.drawEllipse(QPointF(41, 33), 5, 5);  // eyes
    painter.drawEllipse(QPointF(59, 33), 5, 5);
    painter.restore();
}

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
    if (animationsEnabled_ && anchor_ >= 0 && slot > anchor_) {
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
        case domain::TypingPresentation::Tiles: return {theme::metrics::columnWidth, side * 2 + 80};
        case domain::TypingPresentation::FallingLetters: return {theme::metrics::columnWidth, side * 4 + 60};
        case domain::TypingPresentation::FallingWords: return {theme::metrics::columnWidth, side * 4 + 40};
        default: return {theme::metrics::columnWidth, side * 2};
    }
}

QSize TypingCanvas::minimumSizeHint() const {
    const int side = tileSide();
    switch (mode_) {
        case domain::TypingPresentation::Tiles: return {200, side + 70};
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
    if (!(mode_ == domain::TypingPresentation::Tiles && chars_[static_cast<std::size_t>(index)] == U' ')) {
        painter.drawText(rect, Qt::AlignCenter, glyphFor(chars_[static_cast<std::size_t>(index)]));  // a space is an empty box
    }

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

/// The drill strip: up to eight identical boxes in a line. The highlighted box starts at the left, travels to the middle
/// as you type, and stays there while the strip slides left under it; near the end the strip stops and the highlight
/// travels on to the last box. So the strip is always full: it never shows empty places. A space is an empty-looking
/// box, Enter a return box. Each line of the passage (it ends at its Enter) is its own strip: the line in hand moves,
/// the lines after it wait underneath.
void TypingCanvas::paintTiles(QPainter &painter, const QRect &area) const {
    if (chars_.empty()) {
        return;
    }
    constexpr int kSlots = 8;
    constexpr int kMiddle = 3;  // the slot the highlight settles in while the strip slides
    const int n = length();

    std::vector<Word> lines;  // reuses Word as a [first, last] range; a line includes its closing Enter
    int first = 0;
    for (int i = 0; i < n; ++i) {
        if (chars_[static_cast<std::size_t>(i)] == U'\n' || i == n - 1) {
            lines.push_back({first, i});
            first = i + 1;
        }
    }
    std::size_t active = lines.size() - 1;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (cursor_ <= lines[i].last) {
            active = i;
            break;
        }
    }

    const int pad = 10;
    const int gap = std::max(6, static_cast<int>(area.width() * 0.012));
    const int base = tileSide();
    const int side = std::clamp((area.width() - 2 * pad - (kSlots - 1) * gap) / kSlots, 18, static_cast<int>(base * 1.6));
    const qreal scale = static_cast<qreal>(side) / base;
    const int rowHeight = side + gap;
    const QFontMetrics tipMetrics(displayFont(0.85));
    const int tipRoom = tipMetrics.height() + 26;  // space above the first row for the "Start Typing!" tooltip

    const int rowsFit = std::max(1, (area.height() - tipRoom + gap) / rowHeight);
    const int rows = std::min<int>(rowsFit, static_cast<int>(lines.size() - active));
    const int top = area.top() + tipRoom + std::max(0, (area.height() - tipRoom - (rows * rowHeight - gap)) / 2);
    const int left = area.left() + pad + (area.width() - 2 * pad - (kSlots * side + (kSlots - 1) * gap)) / 2;

    const bool running = animationsEnabled_ && fall_.state() == QAbstractAnimation::Running;
    const qreal progress = running ? fall_.currentValue().toReal() : 1.0;
    const qreal slide = (1.0 - progress) * rowHeight;  // the strip is still moving left by this much

    painter.save();
    painter.setClipRect(area.adjusted(2, 2, -2, -2));
    for (int r = 0; r < rows; ++r) {
        const Word &line = lines[active + static_cast<std::size_t>(r)];
        const int lineLength = line.last - line.first + 1;
        // First box shown for a given cursor: it keeps the highlight in the middle, but never scrolls past either end.
        const auto windowStart = [&](int cursor) {
            const int c = std::clamp(cursor, line.first, line.last);
            return line.first + std::clamp(c - line.first - kMiddle, 0, std::max(0, lineLength - kSlots));
        };
        const int start = r == 0 ? windowStart(cursor_) : line.first;
        const bool sliding = r == 0 && start > windowStart(cursor_ - 1);  // the highlight stays put, the strip moves
        const qreal shift = sliding ? slide : 0.0;
        const qreal y = top + r * rowHeight;
        const qreal opacity = r == 0 ? 1.0 : 0.55;
        if (shift > 0) {  // the box just typed slides off to the left
            paintTile(painter, QRectF(left - rowHeight + shift, y, side, side), start - 1, scale, (1.0 - progress) * opacity);
        }
        for (int slot = 0; slot < kSlots && start + slot <= line.last; ++slot) {
            paintTile(painter, QRectF(left + slot * rowHeight + shift, y, side, side), start + slot, scale, opacity);
        }
    }
    painter.restore();

    if (cursor_ == 0) {  // nothing typed yet: tell the learner where to begin
        const QString tip = tr("Start Typing!");
        const int bubbleWidth = tipMetrics.horizontalAdvance(tip) + 28;
        const int bubbleHeight = tipMetrics.height() + 12;
        const QRectF bubble(left, top - bubbleHeight - 10, bubbleWidth, bubbleHeight);
        painter.save();
        painter.setPen(Qt::NoPen);
        painter.setBrush(highContrast_ ? palette().color(QPalette::Text) : QColor(70, 70, 74));
        painter.drawRoundedRect(bubble, 7, 7);
        const qreal cx = left + side / 2.0;
        painter.drawPolygon(QPolygonF({{cx - 8, bubble.bottom() - 1}, {cx + 8, bubble.bottom() - 1}, {cx, bubble.bottom() + 8}}));
        painter.setFont(displayFont(0.85));
        painter.setPen(highContrast_ ? palette().color(QPalette::Base) : QColor(Qt::white));
        painter.drawText(bubble, Qt::AlignCenter, tip);
        painter.restore();
    }
}

void TypingCanvas::paintFallingLetters(QPainter &painter, const QRect &area) const {
    if (chars_.empty()) {
        return;
    }
    const auto tokens = theme::fromPalette(palette(), highContrast_);
    // Each letter falls down the lane of its own key: the keyboard sits directly below this canvas at the same
    // width, so the lane is just the key's horizontal position scaled to our width.
    const double pad = KeyboardWidget::kBoardPadding;
    const double boardWidth = std::max(1.0, width() - 2 * pad);
    const int side = std::max(18, std::min(tileSide(), static_cast<int>(boardWidth / 15.0 * 0.92)));
    const qreal scale = static_cast<qreal>(side) / tileSide();
    const int small = static_cast<int>(side * 0.7);
    const int historyHeight = small + 10;
    const int slot = static_cast<int>(side * 1.2);
    const int groundY = area.bottom() - historyHeight;
    const qreal fall = (animationsEnabled_ && fall_.state() == QAbstractAnimation::Running)
                           ? (1.0 - fall_.currentValue().toReal()) * slot : 0.0;

    const auto laneX = [&](int index) {
        const double fraction = KeyboardWidget::laneCenter(chars_[static_cast<std::size_t>(index)]);
        return pad + (fraction < 0 ? 0.5 : fraction) * boardWidth;
    };

    // The ground the letters land on.
    painter.setPen(QPen(palette().color(QPalette::Mid), 2));
    painter.drawLine(area.left() + 4, groundY, area.right() - 4, groundY);

    // A dashed guide drops from the next letter to its key.
    if (cursor_ < length()) {
        QColor guide = palette().color(QPalette::Highlight);
        guide.setAlpha(150);
        painter.setPen(QPen(guide, 2, Qt::DashLine));
        const double x = laneX(cursor_);
        painter.drawLine(QPointF(x, groundY - 4 - side * 0.0 - fall), QPointF(x, groundY));
    }

    // As many letters as fit between the ground and the top of the box are in the air at once.
    const int queue = std::clamp((groundY - area.top() - side) / std::max(1, slot), kQueueLetters, 9);
    for (int k = std::min(queue, length() - 1 - cursor_); k >= 0; --k) {
        const int index = cursor_ + k;
        if (index >= length()) {
            continue;
        }
        const qreal y = groundY - 4 - side - k * slot - fall;
        if (y < area.top()) {
            continue;  // never draw a half-clipped letter
        }
        paintTile(painter, QRectF(laneX(index) - side / 2.0, y, side, side), index, scale, std::max(0.3, 1.0 - 0.1 * k));
    }

    // Recently typed letters, newest on the right, each keeping its correct/incorrect cue.
    const int from = std::max(0, cursor_ - kHistory);
    const int count = cursor_ - from;
    const int gap = 6;
    const int rowWidth = count * small + std::max(0, count - 1) * gap;
    const int left = static_cast<int>(width() / 2.0) - rowWidth / 2;
    for (int i = 0; i < count; ++i) {
        paintTile(painter, QRectF(left + i * (small + gap), groundY + 6, small, small), from + i, scale * 0.7, 1.0);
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
    // Rows grow with the room available, so the words stay readable in a tall box.
    const int rowHeight = std::clamp(static_cast<int>(area.height() / (kQueueWords + 1.3)),
                                     static_cast<int>(tileSide() * 1.05), static_cast<int>(tileSide() * 1.8));
    const qreal rowScale = rowHeight / (tileSide() * 1.05);
    const bool running = animationsEnabled_ && fall_.state() == QAbstractAnimation::Running;
    const qreal progress = running ? fall_.currentValue().toReal() : 1.0;
    const qreal fall = (1.0 - progress) * rowHeight;
    const int baseY = area.bottom() - rowHeight;

    for (int k = std::min(kQueueWords, static_cast<int>(list.size()) - 1 - current); k >= 0; --k) {
        const Word &w = list[static_cast<std::size_t>(current + k)];
        const qreal y = baseY - k * rowHeight - fall;
        if (y < area.top()) {
            continue;
        }
        const qreal factor = (k == 0 ? 1.9 : 1.4) * rowScale;
        const QFont f = displayFont(factor);
        const QFontMetrics fm(f);
        int width = 0;
        for (int i = w.first; i <= w.last; ++i) {
            width += fm.horizontalAdvance(glyphFor(chars_[static_cast<std::size_t>(i)]));
        }
        // The platforms zig-zag up the screen, the current one in the middle.
        const qreal shift = k == 0 ? 0.0 : ((k % 2) ? 1.0 : -1.0) * area.width() * 0.12;
        const qreal centre = area.center().x() + shift;
        painter.save();
        painter.setOpacity(k == 0 ? 1.0 : std::max(0.35, 0.85 - 0.2 * k));
        painter.setFont(f);

        // The platform the word stands on.
        const QRectF platform(centre - width / 2.0 - 10, y + rowHeight - 6, width + 20, 6);
        painter.setPen(Qt::NoPen);
        painter.setBrush(k == 0 ? pal.color(QPalette::Highlight) : pal.color(QPalette::Mid));
        painter.drawRoundedRect(platform, 3, 3);

        if (k == 0) {
            // The robot waits at the left end of its platform and hops when a word is finished.
            const qreal robot = rowHeight * 0.95;
            const qreal hop = running ? std::sin(M_PI * progress) * rowHeight * 0.5 : 0.0;
            painter.setOpacity(1.0);
            paintRobot(painter, QRectF(std::max<qreal>(area.left(), platform.left() - robot * 1.05),
                                       platform.top() - robot + 2 - hop, robot, robot),
                       pal, tokens);
            painter.setOpacity(1.0);
        }

        qreal x = centre - width / 2.0;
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
