#pragma once

#include <QColor>
#include <QPalette>

namespace typing::ui::theme {

struct Tokens {
    QColor surface;
    QColor card;
    QColor keyCap;
    QColor keyText;
    QColor target;
    QColor correct;
    QColor incorrect;
    QColor incorrectBackground;
    QColor pending;
    bool dark = false;
};

inline Tokens fromPalette(const QPalette& palette, bool highContrast = false) {
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    if (highContrast) {
        return {palette.color(QPalette::Base), palette.color(QPalette::Base),
                palette.color(QPalette::Base), palette.color(QPalette::ButtonText),
                palette.color(QPalette::Highlight), Qt::white, Qt::yellow,
                QColor(55, 55, 0), palette.color(QPalette::Text), true};
    }
    return {dark ? QColor("#1C2127") : QColor("#F6F7F9"),
            dark ? QColor("#242B33") : QColor("#FFFFFF"),
            dark ? QColor("#2E3640") : QColor("#FFFFFF"),
            dark ? QColor("#C9D1D9") : QColor("#3B4350"),
            dark ? QColor("#2FB5A3") : QColor("#0E8C7C"),
            dark ? QColor(125, 226, 150) : QColor(17, 110, 47),
            dark ? QColor(255, 138, 138) : QColor(175, 25, 25),
            dark ? QColor(90, 28, 28) : QColor(255, 224, 224),
            dark ? QColor(175, 182, 194) : QColor(95, 102, 114), dark};
}

}  // namespace typing::ui::theme
