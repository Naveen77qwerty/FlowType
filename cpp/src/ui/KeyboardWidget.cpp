#include "ui/KeyboardWidget.h"

#include "application/KeyboardBoard.h"
#include "application/KeyboardLayout.h"
#include "ui/FingerColors.h"
#include "ui/Theme.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QSizePolicy>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QTimer>

#include <algorithm>

namespace typing::ui {
namespace {

QColor zoneColor(application::Finger finger) { return fingerColor(finger); }

}  // namespace

KeyboardWidget::KeyboardWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("onScreenKeyboard"));
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(QStringLiteral("On-screen keyboard"));
    setAccessibleDescription(QStringLiteral("Finger zones and the next target key."));
    // The owning view decides whether the keyboard is shown at all.
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

// Every board is 15 key units wide and 5 rows tall (ANSI and ISO alike), so its shape follows from the width alone.
namespace {
using application::kBoardRows;
using application::kBoardUnits;
constexpr double kPad = KeyboardWidget::kBoardPadding;
}  // namespace

QSize KeyboardWidget::sizeHint() const { return {theme::metrics::keyboardWidth, heightForWidth(theme::metrics::keyboardWidth)}; }
QSize KeyboardWidget::minimumSizeHint() const { return {450, heightForWidth(450)}; }
bool KeyboardWidget::hasHeightForWidth() const { return true; }
int KeyboardWidget::heightForWidth(int width) const {
    return static_cast<int>(((width - 2 * kPad) / kBoardUnits) * kBoardRows + 2 * kPad);
}

void KeyboardWidget::setLessonKeys(const std::vector<std::string>& keyIds) {
    lessonKeys_ = keyIds;
    update();
}

void KeyboardWidget::setTarget(char32_t expected) {
    target_ = expected;
    if (expected == 0) {
        setAccessibleDescription(QStringLiteral("On-screen keyboard."));
    } else {
        const auto& layout = application::KeyboardLayout::current();
        const auto* key = layout.find(expected);
        const QString label = key ? QString::fromStdString(key->label) : QString::fromUcs4(&expected, 1);
        const QString finger = QString::fromStdString(layout.fingerLabel(expected));
        setAccessibleDescription(QStringLiteral("Next: %1 · %2").arg(label, finger));
    }
    update();
}

void KeyboardWidget::flashPressed(char32_t typed) { setFlash(typed, false); }
void KeyboardWidget::flashWrong(char32_t typed) { setFlash(typed, true); }

void KeyboardWidget::setFlash(char32_t typed, bool wrong) {
    flashKey_ = typed;
    wrongFlash_ = wrong;
    update();
    QTimer::singleShot(wrong ? 200 : 120, this, [this, typed]() {
        if (flashKey_ == typed) {
            flashKey_ = 0;
            wrongFlash_ = false;
            update();
        }
    });
}

void KeyboardWidget::setGuideVisible(bool visible) {
    guideVisible_ = visible;
    update();
}


namespace {

using application::BoardCap;

const application::KeyInfo *findById(const std::string &id) {
    if (id.empty()) {
        return nullptr;
    }
    for (const auto &key : application::KeyboardLayout::current().keys()) {
        if (key.id == id) {
            return &key;
        }
    }
    return nullptr;
}

/// The Shift cap to use for a shifted character: the one on the other hand from the typing key.
std::string shiftIdFor(const application::KeyInfo &key) {
    return key.hand == application::Hand::Left ? "shift-right" : "shift-left";
}

}  // namespace

double KeyboardWidget::laneCenter(char32_t typed) {
    const auto &layout = application::KeyboardLayout::current();
    const application::KeyInfo *info = layout.find(typed);
    if (!info) {
        return -1.0;
    }
    for (const auto &row : application::boardRows(layout)) {
        double x = 0.0;
        for (const BoardCap &cap : row) {
            if (cap.id == info->id) {
                return (x + cap.units / 2.0) / kBoardUnits;
            }
            x += cap.units;
        }
    }
    return -1.0;
}

void KeyboardWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto tokens = theme::fromPalette(palette());
    const auto &layout = application::KeyboardLayout::current();

    const double unit = std::max(8.0, std::min((width() - 2 * kPad) / kBoardUnits, (height() - 2 * kPad) / kBoardRows));
    const double boardWidth = unit * kBoardUnits;
    const double boardHeight = unit * kBoardRows;
    const double left = (width() - boardWidth) / 2.0;
    const double top = (height() - boardHeight) / 2.0;
    const double gap = unit * 0.07;

    // The chassis the keys sit in.
    painter.setPen(QPen(palette().color(QPalette::Mid), 1.5));
    painter.setBrush(tokens.dark ? tokens.surface.darker(115) : tokens.surface.darker(104));
    painter.drawRoundedRect(QRectF(left - kPad * 0.7, top - kPad * 0.7, boardWidth + kPad * 1.4, boardHeight + kPad * 1.4),
                            unit * 0.22, unit * 0.22);

    const char32_t target = target_;
    const application::KeyInfo *targetKey = target ? layout.find(target) : nullptr;
    const std::string targetShift =
        (targetKey && layout.needsShift(target)) ? shiftIdFor(*targetKey) : std::string{};
    const application::KeyInfo *flashed = flashKey_ ? layout.find(flashKey_) : nullptr;

    QFont keyFont = font();
    keyFont.setStyleHint(QFont::SansSerif);

    const auto rows = application::boardRows(layout);
    for (std::size_t row = 0; row < rows.size(); ++row) {
        double x = left;
        for (const BoardCap &cap : rows[row]) {
            const double capLeft = x;
            x += cap.units * unit;
            if (cap.shape == BoardCap::Shape::Spacer) {
                continue;  // the lower part of an ISO Enter is drawn with the Enter
            }
            QRectF rect(capLeft + gap / 2, top + row * unit + gap / 2, cap.units * unit - gap, unit - gap);
            // The ISO Enter is an L: the full-width cap in its own row plus a narrower part reaching down one more row.
            // The label sits in the tall part.
            QPainterPath isoEnter;
            if (cap.shape == BoardCap::Shape::IsoEnter) {
                const QRectF tall(capLeft + 0.25 * unit + gap / 2, rect.top(), cap.units * unit - 0.25 * unit - gap,
                                  2 * unit - gap);
                isoEnter.addRoundedRect(rect, unit * 0.14, unit * 0.14);
                QPainterPath lower;
                lower.addRoundedRect(tall, unit * 0.14, unit * 0.14);
                isoEnter = isoEnter.united(lower);
                rect = tall;
            }

            const std::string id = cap.id;
            const application::KeyInfo *info = findById(id);
            const bool isShift = id == "shift-left" || id == "shift-right";
            const bool isTarget = (info && targetKey && info == targetKey) || (!targetShift.empty() && id == targetShift);
            const bool isFlashed = info && flashed && info == flashed;
            bool isLessonKey = std::find(lessonKeys_.begin(), lessonKeys_.end(), id) != lessonKeys_.end();
            if (isShift && std::find(lessonKeys_.begin(), lessonKeys_.end(), "shift") != lessonKeys_.end()) {
                isLessonKey = true;
            }

            QColor fill = tokens.keyCap;
            if (guideVisible_) {
                const application::Finger finger = isShift ? application::Finger::Pinky : (info ? info->finger : application::Finger::Pinky);
                if (info || isShift) {
                    QColor tint = zoneColor(finger);
                    fill = QColor((tint.red() + tokens.keyCap.red() * 2) / 3, (tint.green() + tokens.keyCap.green() * 2) / 3,
                                  (tint.blue() + tokens.keyCap.blue() * 2) / 3);
                    if (tokens.dark) {
                        fill = QColor((tint.red() + tokens.keyCap.red()) / 2, (tint.green() + tokens.keyCap.green()) / 2,
                                      (tint.blue() + tokens.keyCap.blue()) / 2);
                    }
                }
            }
            if (isLessonKey) fill = fill.lighter(115);
            if (isFlashed && !wrongFlash_) fill = fill.lighter(130);
            if (isTarget) fill = tokens.target;

            painter.setBrush(fill);
            const bool wrongNow = isFlashed && wrongFlash_;
            painter.setPen(QPen(wrongNow ? tokens.incorrect : (isTarget ? tokens.target.lighter(130) : palette().color(QPalette::Mid)),
                                isTarget || wrongNow ? 2.5 : 1.0));
            if (cap.shape == BoardCap::Shape::IsoEnter) {
                painter.drawPath(isoEnter);
            } else {
                painter.drawRoundedRect(rect, unit * 0.14, unit * 0.14);
            }

            // Label colour: target keys use the contrast colour, spare keys are dimmed.
            QColor textColor = isTarget ? (tokens.dark ? Qt::black : Qt::white) : ((info || isShift) ? tokens.keyText : tokens.pending);
            painter.setPen(textColor);

            const auto drawFitted = [&](const QString &text, const QRectF &area, qreal pixelFactor, Qt::Alignment align) {
                QFont f = keyFont;
                f.setPixelSize(std::max(7, static_cast<int>(unit * pixelFactor)));
                f.setBold(isTarget);
                while (f.pixelSize() > 6 && QFontMetricsF(f).horizontalAdvance(text) > area.width() - 4.0) {
                    f.setPixelSize(f.pixelSize() - 1);
                }
                painter.setFont(f);
                painter.drawText(area, align, text);
            };

            if (wrongNow) {
                drawFitted(QStringLiteral("×"), rect, 0.5, Qt::AlignCenter);
            } else if (info && info->shifted != info->base &&
                       QString::fromStdString(info->label) == QString::fromUcs4(&info->base, 1)) {
                // Symbol keys carry both characters, shifted above, like the printed cap. (A letter key's label is its
                // capital, and Tab, Enter and Space have no shifted character.)
                const QRectF upper(rect.left(), rect.top() + rect.height() * 0.06, rect.width(), rect.height() * 0.46);
                const QRectF lower(rect.left(), rect.top() + rect.height() * 0.48, rect.width(), rect.height() * 0.46);
                drawFitted(QString::fromUcs4(&info->shifted, 1), upper, 0.30, Qt::AlignCenter);
                drawFitted(QString::fromUcs4(&info->base, 1), lower, 0.34, Qt::AlignCenter);
            } else {
                const QString label = QString::fromStdString(info ? info->label : cap.label);
                const bool word = label.size() > 1;
                drawFitted(label, rect, word ? 0.27 : 0.40, Qt::AlignCenter);
            }

            // The raised bars on F and J that guide the index fingers.
            if (id == "f" || id == "j") {
                painter.setPen(QPen(textColor, std::max(1.5, unit * 0.04)));
                const double y = rect.bottom() - rect.height() * 0.14;
                painter.drawLine(QPointF(rect.center().x() - rect.width() * 0.16, y), QPointF(rect.center().x() + rect.width() * 0.16, y));
            }
        }
    }
}

}  // namespace typing::ui
