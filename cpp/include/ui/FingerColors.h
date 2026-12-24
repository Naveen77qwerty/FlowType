#pragma once

#include "application/KeyboardLayout.h"
#include "ui/Theme.h"

#include <QColor>
#include <QPointF>
#include <QPolygonF>

#include <array>
#include <cmath>

namespace typing::ui {

/// The colour a scheme gives a finger when the learner has not chosen one: a ramp of greys in Monochrome, the original
/// hues in Color, and each other theme's own set.
inline QColor defaultFingerColor(theme::ColorScheme scheme, application::Finger finger) {
    if (const theme::ThemeSpec *spec = theme::themeSpec(scheme)) {
        return spec->fingers[static_cast<std::size_t>(finger)];
    }
    if (scheme == theme::ColorScheme::Monochrome) {
        switch (finger) {
            case application::Finger::Pinky: return QColor("#6A6A6A");
            case application::Finger::Ring: return QColor("#858585");
            case application::Finger::Middle: return QColor("#A0A0A0");
            case application::Finger::Index: return QColor("#BBBBBB");
            case application::Finger::Thumb: return QColor("#D6D6D6");
        }
    } else {
        switch (finger) {
            case application::Finger::Pinky: return QColor("#B07AA1");
            case application::Finger::Ring: return QColor("#4E79A7");
            case application::Finger::Middle: return QColor("#59A14F");
            case application::Finger::Index: return QColor("#EDC948");
            case application::Finger::Thumb: return QColor("#9C755F");
        }
    }
    return Qt::transparent;
}

/// The accents the learner chose, by finger in the order pinky, ring, middle, index, thumb. An invalid QColor means
/// "use the scheme's colour". Set by MainWindow from the saved settings.
inline std::array<QColor, 5>& customFingerAccents() {
    static std::array<QColor, 5> accents;
    return accents;
}

/// One colour per finger zone, shared by the on-screen keyboard and the hands diagram so they always agree.
inline QColor fingerColor(application::Finger finger) {
    const QColor& custom = customFingerAccents()[static_cast<std::size_t>(finger)];
    return custom.isValid() ? custom : defaultFingerColor(theme::activeScheme(), finger);
}

/// A key cap tinted with its finger's colour: a third of the tint on light themes, half on dark ones.
inline QColor tintedKeyFill(const QColor &tint, const theme::Tokens &tokens) {
    const int keep = tokens.dark ? 1 : 2;
    return QColor((tint.red() + tokens.keyCap.red() * keep) / (keep + 1),
                  (tint.green() + tokens.keyCap.green() * keep) / (keep + 1),
                  (tint.blue() + tokens.keyCap.blue() * keep) / (keep + 1));
}

/// The label colour on a key filled with `fill`: the theme's own where it reads at WCAG AA, else black or white,
/// whichever reads better (one of them always reaches 4.5:1). A bright tint on a dark theme needs dark text.
inline QColor keyLabelColor(const QColor &fill, const theme::Tokens &tokens) {
    return theme::contrastRatio(tokens.keyText, fill) >= 4.5 ? tokens.keyText : theme::readableOn(fill);
}

inline const char *fingerWord(application::Finger finger) {
    switch (finger) {
        case application::Finger::Pinky: return "pinky";
        case application::Finger::Ring: return "ring finger";
        case application::Finger::Middle: return "middle finger";
        case application::Finger::Index: return "index finger";
        case application::Finger::Thumb: return "thumb";
    }
    return "finger";
}

/// A five-pointed star polygon centred on `center`.
inline QPolygonF starShape(const QPointF &center, qreal radius) {
    QPolygonF polygon;
    for (int i = 0; i < 10; ++i) {
        const qreal angle = -M_PI / 2.0 + i * M_PI / 5.0;
        const qreal r = (i % 2 == 0) ? radius : radius * 0.45;
        polygon << QPointF(center.x() + r * std::cos(angle), center.y() + r * std::sin(angle));
    }
    return polygon;
}

}  // namespace typing::ui
