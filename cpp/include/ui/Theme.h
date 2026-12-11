#pragma once

#include <QPushButton>
#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QPalette>
#include <QScrollArea>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

namespace typing::ui::theme {

/// Layout metrics shared by every view. Plain pixels are fine for gutters and radii;
/// anything that holds text derives its size from the widget's font instead.
namespace metrics {
inline constexpr int columnWidth = 720;
/// The lesson screen has a side panel on each side of the typing view and keyboard.
inline constexpr int wideColumnWidth = 1500;
inline constexpr int pageMarginX = 32;
inline constexpr int pageMarginY = 12;
inline constexpr int spacing = 12;
inline constexpr int cardRadius = 14;
inline constexpr int smallRadius = 10;
/// Below this view height the on-screen keyboard is hidden; the "Next:" guidance line still names the key.
inline constexpr int keyboardMinViewHeight = 640;
/// Practice stacks filters, metrics and a summary above the passage, so it needs more room before showing the keyboard.
inline constexpr int practiceKeyboardMinViewHeight = 780;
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

/// Gives `page` a centred content column of at most metrics::columnWidth inside a scroll area and returns the
/// column's layout. When the window is shorter than the content (small window, large text size) the page scrolls
/// instead of squeezing widgets into each other. Margins stay fixed on purpose: margins that follow the window
/// width feed back into the layout's minimum width and make the window grow without bound.
inline QVBoxLayout* makeCenteredColumn(QWidget* page, int maxWidth = metrics::columnWidth) {
    auto* pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("pageScrollArea"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setFocusPolicy(Qt::NoFocus);
    pageLayout->addWidget(scroll);
    auto* body = new QWidget();
    body->setObjectName(QStringLiteral("pageScrollBody"));
    scroll->setWidget(body);
    auto* outer = new QHBoxLayout(body);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* column = new QWidget(body);
    column->setObjectName(QStringLiteral("contentColumn"));
    column->setMaximumWidth(maxWidth);
    auto* layout = new QVBoxLayout(column);
    layout->setContentsMargins(metrics::pageMarginX, metrics::pageMarginY, metrics::pageMarginX, metrics::pageMarginY);
    layout->setSpacing(metrics::spacing);
    outer->addStretch(1);
    outer->addWidget(column, 100);
    outer->addStretch(1);
    return layout;
}

/// One card look for frames, labels and panels. `selector` is a Qt style sheet selector such as "QFrame#card" or "QLabel".
/// Colour, border, radius and padding only: never font-size, which would defeat the text-size setting.
/// Centres a narrow page inside a wide one: `host` gets a row of stretch, a body capped at `maxWidth`, stretch.
/// Returns the body's layout with no margins; the wide column around it already supplies them. The default width
/// is the content width of a makeCenteredColumn() page, so narrow pages line up whichever helper built them.
inline QVBoxLayout* centerInside(QWidget* host, int maxWidth = metrics::columnWidth - 2 * metrics::pageMarginX) {
    auto* row = new QHBoxLayout(host);
    row->setContentsMargins(0, 0, 0, 0);
    auto* body = new QWidget(host);
    body->setMaximumWidth(maxWidth);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    row->addWidget(body, 100);
    row->addStretch(1);
    return layout;
}

inline QString cardStyleSheet(const QString& selector, int padding = 14, int radius = metrics::cardRadius,
                              bool emphasised = false) {
    // The emphasised card keeps the same box size (2 px border either way) so highlighting never shifts the layout.
    return QStringLiteral("%1 { background: palette(base); border: 2px solid %4; border-radius: %2px; padding: %3px; }")
        .arg(selector).arg(radius).arg(padding)
        .arg(emphasised ? QStringLiteral("palette(highlight)") : QStringLiteral("palette(mid)"));
}

/// The one push-button look, applied to the whole page stack. Keyboard focus is unmistakable (filled), a button
/// with the dynamic property primary=true is the page's main action (highlight border, bold), and a disabled button
/// has a dashed border so it reads as disabled even in high contrast, where every colour is yellow.
inline QString focusButtonStyleSheet() {
    return QStringLiteral(
        "QPushButton { background: palette(button); color: palette(button-text); border: 2px solid palette(mid); "
        "border-radius: 8px; padding: 6px 14px; }"
        "QPushButton[primary=\"true\"] { border-color: palette(highlight); font-weight: bold; }"
        "QPushButton:hover { border-color: palette(highlight); }"
        "QPushButton:focus { border: 2px solid palette(highlight); background: palette(highlight); "
        "color: palette(highlighted-text); outline: none; }"
        "QPushButton:disabled { border-style: dashed; border-color: palette(mid); color: palette(mid); }");
}

/// Marks `button` as its page's main action (see focusButtonStyleSheet()).
inline void setPrimary(QPushButton* button) { button->setProperty("primary", true); }

inline QString groupBoxStyleSheet() {
    return QStringLiteral(
        "QGroupBox { border: 1px solid palette(mid); border-radius: 12px; margin-top: 8px; padding: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }");
}

inline QString compactGroupBoxStyleSheet() {
    return QStringLiteral(
        "QGroupBox { border: 1px solid palette(mid); border-radius: 10px; margin-top: 6px; padding: 2px 8px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }");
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
