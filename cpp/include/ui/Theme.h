#pragma once

#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>
#include <QWidget>

#include <algorithm>

namespace typing::ui::theme {

/// Layout metrics shared by every view. Plain pixels are fine for gutters and radii;
/// anything that holds text derives its size from the widget's font instead.
namespace metrics {
inline constexpr int columnWidth = 720;
inline constexpr int pageMarginX = 32;
inline constexpr int pageMarginY = 24;
inline constexpr int spacing = 12;
inline constexpr int cardRadius = 14;
inline constexpr int smallRadius = 10;
}  // namespace metrics

/// Type roles. Sizes are base point sizes; MainWindow::applyPreferences() scales them with the text-size setting.
enum class TextRole { Title, Heading, Subheading };

inline void setTextRole(QWidget* widget, TextRole role) {
    QFont font = widget->font();
    switch (role) {
        case TextRole::Title: font.setPointSize(22); break;
        case TextRole::Heading: font.setPointSize(18); break;
        case TextRole::Subheading: font.setPointSize(15); break;
    }
    font.setBold(true);
    widget->setFont(font);
}

/// Left/right margin that keeps content in a centred column of metrics::columnWidth.
inline int centeredMargin(int widgetWidth) {
    return std::max(metrics::pageMarginX, (widgetWidth - metrics::columnWidth) / 2);
}

/// One card look for frames, labels and panels. `selector` is a Qt style sheet selector such as "QFrame#card" or "QLabel".
/// Colour, border, radius and padding only: never font-size, which would defeat the text-size setting.
inline QString cardStyleSheet(const QString& selector, int padding = 14, int radius = metrics::cardRadius) {
    return QStringLiteral("%1 { background: palette(base); border: 1px solid palette(mid); border-radius: %2px; padding: %3px; }")
        .arg(selector).arg(radius).arg(padding);
}

inline QString groupBoxStyleSheet() {
    return QStringLiteral(
        "QGroupBox { border: 1px solid palette(mid); border-radius: 12px; margin-top: 8px; padding: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }");
}

inline QString progressLineStyleSheet() {
    return QStringLiteral(
        "QProgressBar { border: 0; border-radius: 2px; background: palette(mid); }"
        "QProgressBar::chunk { border-radius: 2px; background: palette(highlight); }");
}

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
