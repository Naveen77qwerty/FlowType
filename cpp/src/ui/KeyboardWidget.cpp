#include "ui/KeyboardWidget.h"

#include "application/KeyboardLayout.h"
#include "ui/Theme.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QSizePolicy>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QTimer>

#include <algorithm>

namespace typing::ui {
namespace {

QColor zoneColor(application::Finger finger) {
    switch (finger) {
        case application::Finger::Pinky: return QColor("#B07AA1");
        case application::Finger::Ring: return QColor("#4E79A7");
        case application::Finger::Middle: return QColor("#59A14F");
        case application::Finger::Index: return QColor("#EDC948");
        case application::Finger::Thumb: return QColor("#9C755F");
    }
    return Qt::transparent;
}

}  // namespace

KeyboardWidget::KeyboardWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("onScreenKeyboard"));
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(QStringLiteral("On-screen keyboard"));
    setAccessibleDescription(QStringLiteral("Finger zones and the next target key."));
    // The owning view decides whether the keyboard is shown at all; this is only the smallest readable size.
    setMinimumHeight(112);
}

QSize KeyboardWidget::sizeHint() const { return {640, 170}; }

void KeyboardWidget::setLessonKeys(const std::vector<std::string>& keyIds) {
    lessonKeys_ = keyIds;
    update();
}

void KeyboardWidget::setTarget(char32_t expected) {
    target_ = expected;
    if (expected == 0) {
        setAccessibleDescription(QStringLiteral("On-screen keyboard."));
    } else {
        const auto& layout = application::KeyboardLayout::usQwerty();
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

void KeyboardWidget::setHighContrast(bool enabled) {
    highContrast_ = enabled;
    update();
}

void KeyboardWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto tokens = theme::fromPalette(palette(), highContrast_);
    const auto& keys = application::KeyboardLayout::usQwerty().keys();
    const double unit = qMin((width() - 16.0) / 14.0, (height() - 34.0) / 5.0);
    const double keyHeight = qMax(18.0, unit * 0.72);
    const double rowGap = qMax(3.0, unit * 0.12);
    const double xOrigin = (width() - unit * 14.0) / 2.0;
    const double yOrigin = qMax(4.0, (height() - (keyHeight * 5.0 + rowGap * 4.0 + 26.0)) / 2.0);
    QFont keyFont = font();
    keyFont.setStyleHint(QFont::Monospace);
    keyFont.setPointSizeF(qMax(8.0, font().pointSizeF() * 0.72));

    for (const auto& key : keys) {
        const double left = key.xCenter * unit * 14.0 + xOrigin - unit * 0.48;
        const double top = yOrigin + key.row * (keyHeight + rowGap);
        QRectF rect(left, top, qMax(unit * 0.58, unit * key.width * 0.86), keyHeight);
        const bool isTarget = target_ != 0 && application::KeyboardLayout::usQwerty().find(target_) == &key;
        const bool isFlashed = flashKey_ != 0 && application::KeyboardLayout::usQwerty().find(flashKey_) == &key;
        const bool isLessonKey = std::find(lessonKeys_.begin(), lessonKeys_.end(), key.id) != lessonKeys_.end();
        QColor fill = tokens.keyCap;
        if (guideVisible_ && !highContrast_) {
            QColor tint = zoneColor(key.finger);
            tint.setAlpha(36);
            fill = tint;
            fill.setRgb((fill.red() + tokens.keyCap.red()) / 2,
                        (fill.green() + tokens.keyCap.green()) / 2,
                        (fill.blue() + tokens.keyCap.blue()) / 2);
        }
        if (isLessonKey) fill = fill.lighter(112);
        if (isFlashed && !wrongFlash_) fill = fill.lighter(125);
        if (isTarget) fill = tokens.target;
        painter.setBrush(fill);
        painter.setPen(QPen(isFlashed && wrongFlash_ ? tokens.incorrect :
                            (isTarget ? tokens.target : palette().color(QPalette::Mid)),
                            isTarget || (isFlashed && wrongFlash_) ? 2.0 : 1.0));
        painter.drawRoundedRect(rect, 5, 5);
        painter.setPen(isTarget ? (tokens.dark ? Qt::black : Qt::white) : tokens.keyText);
        const QString label = isFlashed && wrongFlash_ ? QStringLiteral("×") : QString::fromStdString(key.label);
        // Shrink the label until it fits the key, so "Tab" and "Enter" are never clipped.
        QFont fitted = keyFont;
        while (fitted.pointSizeF() > 5.0 &&
               QFontMetricsF(fitted).horizontalAdvance(label) > rect.width() - 4.0) {
            fitted.setPointSizeF(fitted.pointSizeF() - 0.5);
        }
        painter.setFont(fitted);
        painter.drawText(rect, Qt::AlignCenter, label);
        if (isTarget && application::KeyboardLayout::usQwerty().needsShift(target_)) {
            painter.setFont(font());
            painter.drawText(rect.adjusted(0, -2, 0, -2), Qt::AlignTop | Qt::AlignHCenter,
                             QStringLiteral("Shift"));
        }
    }
}

}  // namespace typing::ui
