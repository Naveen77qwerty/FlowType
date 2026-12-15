#pragma once

#include <QApplication>
#include <QPushButton>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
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
/// Space between the Back button and the page heading (and between buttons in a page header).
inline constexpr int headerSpacing = 12;
/// Below this view height the on-screen keyboard is hidden; the "Next:" guidance line still names the key.
inline constexpr int keyboardMinViewHeight = 640;
/// The on-screen keyboard is one size on every page: this wide, and as tall as its shape makes it. It is not stretched
/// to fill its column. Below this view width there is no room for it beside the side panels, so it is hidden.
inline constexpr int keyboardWidth = 760;
inline constexpr int keyboardMinViewWidth = 1180;
/// Corner radius of every control (buttons, menus, text boxes, lists, check boxes), so they read as one family.
inline constexpr int controlRadius = 10;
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

/// The one push-button look, applied to the whole page stack. Every state has its own face: hover lifts the button,
/// pressed and keyboard focus fill it (focus is unmistakable), a button with the dynamic property primary=true is the
/// page's main action (filled, bold), and a disabled button has a dashed border so it reads as disabled without
/// relying on colour alone.
inline QString focusButtonStyleSheet() {
    return QStringLiteral(
        "QPushButton { background: palette(button); color: palette(button-text); border: 2px solid palette(mid); "
        "border-radius: 10px; padding: 6px 14px; min-height: 28px; }"
        "QPushButton[primary=\"true\"] { background: palette(highlight); color: palette(highlighted-text); "
        "border-color: palette(highlight); font-weight: bold; }"
        "QPushButton:hover { background: palette(midlight); border-color: palette(highlight); }"
        "QPushButton[primary=\"true\"]:hover { background: palette(highlight); border-color: palette(button-text); }"
        "QPushButton:pressed { background: palette(highlight); color: palette(highlighted-text); "
        "border-color: palette(highlight); }"
        "QPushButton:focus { border: 2px solid palette(highlight); background: palette(highlight); "
        "color: palette(highlighted-text); outline: none; }"
        "QPushButton[primary=\"true\"]:focus { border-color: palette(button-text); }"
        "QPushButton:disabled { background: palette(button); color: palette(mid); border-style: dashed; "
        "border-color: palette(mid); }");
}

/// Selection menus (combo boxes) in the same look as the push buttons: the same height, border, radius and padding, a
/// highlighted border while open or hovered, and a drop-down list in the card look. Applied with the button look.
/// A small line drawing in `color`, saved once as an image file a style sheet can point at (a style sheet can only draw
/// an arrow or a tick from an image). Returns its path, forward slashes, or an empty string if it could not be written.
inline QString drawnImage(const QString& name, const QColor& color, const QPolygonF& line, double penWidth) {
    const QString directory = QDir::tempPath() + QStringLiteral("/flowtype-menu-arrows");
    QDir().mkpath(directory);
    const QString path = QStringLiteral("%1/%2-%3.png").arg(directory, name, color.name().mid(1));
    if (!QFile::exists(path)) {
        QImage image(24, 24, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(color, penWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(line);
        painter.end();
        if (!image.save(path)) {
            return {};
        }
    }
    return path;
}

/// The drop-down chevron of a selection menu.
inline QString comboArrowImage(const QColor& color) {
    return drawnImage(QStringLiteral("arrow"), color, QPolygonF({QPointF(6.5, 9.0), QPointF(12.0, 15.0), QPointF(17.5, 9.0)}),
                      2.6);
}

/// The tick of a checked check box or menu entry.
inline QString tickImage(const QColor& color) {
    return drawnImage(QStringLiteral("tick"), color,
                      QPolygonF({QPointF(5.0, 12.5), QPointF(10.0, 17.5), QPointF(19.0, 7.0)}), 3.0);
}

inline QString comboBoxStyleSheet(const QPalette& palette) {
    const QString rest = comboArrowImage(palette.color(QPalette::ButtonText));
    const QString focused = comboArrowImage(palette.color(QPalette::HighlightedText));
    return QStringLiteral(
        "QComboBox { background: palette(button); color: palette(button-text); border: 2px solid palette(mid); "
        "border-radius: 10px; padding: 6px 14px; min-height: 28px; }"
        "QComboBox:hover { background: palette(midlight); border-color: palette(highlight); }"
        "QComboBox:on { border-color: palette(highlight); }"
        "QComboBox:focus { border: 2px solid palette(highlight); background: palette(highlight); "
        "color: palette(highlighted-text); }"
        "QComboBox QAbstractItemView { background: palette(base); color: palette(text); "
        "border: 2px solid palette(mid); border-radius: 10px; padding: 4px; outline: none; "
        "selection-background-color: palette(highlight); selection-color: palette(highlighted-text); }"
        "QComboBox QAbstractItemView::item { min-height: 28px; padding: 2px 8px; border-radius: 6px; }"
        "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 30px; "
        "border: none; background: transparent; }"
        "QComboBox::down-arrow { image: url(%1); width: 18px; height: 18px; }"
        "QComboBox::down-arrow:focus { image: url(%2); }")
        .arg(rest, focused);
}

/// Pop-up menus (the keyboard's quick settings) in the same card look as a selection menu's list: rounded, a border,
/// entries that fill with the highlight under the pointer or keyboard, a tick on the chosen entry, thin separators.
inline QString menuStyleSheet(const QPalette& palette) {
    const QString tick = tickImage(palette.color(QPalette::Text));
    const QString tickSelected = tickImage(palette.color(QPalette::HighlightedText));
    return QStringLiteral(
        "QMenu { background: palette(base); color: palette(text); border: 2px solid palette(mid); "
        "border-radius: 10px; padding: 6px; }"
        "QMenu::item { padding: 6px 16px 6px 32px; border-radius: 6px; min-height: 20px; }"
        "QMenu::item:selected { background: palette(highlight); color: palette(highlighted-text); }"
        "QMenu::item:disabled { color: palette(mid); }"
        "QMenu::separator { height: 1px; background: palette(mid); margin: 6px 8px; }"
        "QMenu::indicator { width: 16px; height: 16px; left: 8px; }"
        "QMenu::indicator:exclusive:checked, QMenu::indicator:non-exclusive:checked { image: url(%1); }"
        "QMenu::indicator:exclusive:checked:selected, QMenu::indicator:non-exclusive:checked:selected "
        "{ image: url(%2); }")
        .arg(tick, tickSelected);
}

/// Text boxes, lists and check boxes: the same border, radius and highlight-on-focus as the buttons and menus.
inline QString inputStyleSheet(const QPalette& palette) {
    const QString tick = tickImage(palette.color(QPalette::HighlightedText));
    return QStringLiteral(
        "QLineEdit { background: palette(base); color: palette(text); border: 2px solid palette(mid); "
        "border-radius: 10px; padding: 6px 12px; min-height: 28px; "
        "selection-background-color: palette(highlight); selection-color: palette(highlighted-text); }"
        "QLineEdit:hover { border-color: palette(highlight); }"
        "QLineEdit:focus { border-color: palette(highlight); }"
        "QLineEdit:disabled { border-style: dashed; color: palette(mid); }"
        "QListWidget { background: palette(base); border: 2px solid palette(mid); border-radius: 12px; padding: 6px; }"
        "QListWidget:focus { border-color: palette(highlight); }"
        "QCheckBox { spacing: 10px; }"
        "QCheckBox::indicator { width: 1em; height: 1em; border: 2px solid palette(window-text); "
        "border-radius: 5px; background: palette(base); }"
        "QCheckBox::indicator:hover { border-color: palette(highlight); }"
        "QCheckBox::indicator:checked { background: palette(highlight); border-color: palette(highlight); "
        "image: url(%1); }"
        "QCheckBox:focus { outline: 2px solid palette(highlight); }"
        "QCheckBox::indicator:disabled { border-style: dashed; border-color: palette(mid); }")
        .arg(tick);
}

/// Slim scroll bars: a thin rounded handle on a clear track, no arrow buttons. The handle lightens on hover and takes
/// the highlight while dragged. Applied with the button look to the whole page stack.
inline QString scrollBarStyleSheet() {
    return QStringLiteral(
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }"
        "QScrollBar:horizontal { background: transparent; height: 8px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: palette(midlight); border-radius: 4px; min-height: 36px; }"
        "QScrollBar::handle:horizontal { background: palette(midlight); border-radius: 4px; min-width: 36px; }"
        "QScrollBar::handle:hover { background: palette(light); }"
        "QScrollBar::handle:pressed { background: palette(highlight); }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: none; }");
}

/// Every control's look in one style sheet, applied once to the whole page stack so that no page can drift from it.
inline QString controlStyleSheet(const QPalette& palette) {
    return focusButtonStyleSheet() + comboBoxStyleSheet(palette) + menuStyleSheet(palette) + inputStyleSheet(palette) +
           scrollBarStyleSheet();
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

/// The look of the whole app. Monochrome (the default) uses only shades of grey; Color is the original teal, green and
/// red look. Set by MainWindow from the saved settings; every painted widget reads it through fromPalette().
enum class ColorScheme { Monochrome, Color };

inline ColorScheme& activeScheme() {
    static ColorScheme scheme = ColorScheme::Monochrome;
    return scheme;
}

/// The palette with every colour turned into the grey of the same lightness, so system accent colours (a blue
/// highlight, a coloured link) cannot bring colour back into a monochrome app.
inline QPalette grayscale(const QPalette& palette) {
    QPalette gray = palette;
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        for (int role = 0; role < QPalette::NColorRoles; ++role) {
            const auto colorRole = static_cast<QPalette::ColorRole>(role);
            const QColor colour = palette.color(group, colorRole);
            const int level = qGray(colour.rgb());
            gray.setColor(group, colorRole, QColor(level, level, level, colour.alpha()));
        }
    }
    return gray;
}

/// The desktop's own palette, captured the first time it is asked for (before any look is applied).
inline const QPalette& systemPalette() {
    static const QPalette palette = QApplication::palette();
    return palette;
}

/// The palette for an explicit light or dark appearance. Highlight is the one place the schemes differ: grey in
/// Monochrome, the teal accent in Color.
inline QPalette appearancePalette(bool dark, ColorScheme scheme) {
    const QColor window = dark ? QColor("#1C1C1C") : QColor("#F4F4F4");
    const QColor base = dark ? QColor("#242424") : QColor("#FFFFFF");
    const QColor text = dark ? QColor("#E8E8E8") : QColor("#1E1E1E");
    const QColor button = dark ? QColor("#2E2E2E") : QColor("#EAEAEA");
    const QColor disabled = dark ? QColor("#7A7A7A") : QColor("#9A9A9A");
    const bool color = scheme == ColorScheme::Color;
    const QColor highlight = color ? (dark ? QColor("#2FB5A3") : QColor("#0E8C7C")) : (dark ? QColor("#E8E8E8") : QColor("#1E1E1E"));
    const QColor highlightedText = color ? (dark ? QColor(Qt::black) : QColor(Qt::white)) : (dark ? QColor("#111111") : QColor("#FFFFFF"));

    QPalette palette;
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, window);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, dark ? QColor(Qt::white) : QColor(Qt::black));
    palette.setColor(QPalette::ToolTipBase, base);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::PlaceholderText, disabled);
    palette.setColor(QPalette::Light, dark ? QColor("#4A4A4A") : QColor("#FFFFFF"));
    palette.setColor(QPalette::Midlight, dark ? QColor("#3A3A3A") : QColor("#D8D8D8"));
    palette.setColor(QPalette::Mid, dark ? QColor("#5A5A5A") : QColor("#B0B0B0"));
    palette.setColor(QPalette::Dark, dark ? QColor("#101010") : QColor("#8A8A8A"));
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Highlight, highlight);
    palette.setColor(QPalette::HighlightedText, highlightedText);
    palette.setColor(QPalette::Link, color ? highlight : text);
    palette.setColor(QPalette::LinkVisited, color ? highlight : text);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, disabled);
    }
    return palette;
}

inline Tokens fromPalette(const QPalette& palette) {
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    if (activeScheme() == ColorScheme::Monochrome) {
        // Right and wrong are told apart by the wrong character's own background (and by the strike-through the typing
        // views add), never by hue.
        return {dark ? QColor("#1C1C1C") : QColor("#F4F4F4"),
                dark ? QColor("#242424") : QColor("#FFFFFF"),
                dark ? QColor("#2E2E2E") : QColor("#FFFFFF"),
                dark ? QColor("#CFCFCF") : QColor("#3A3A3A"),
                dark ? QColor("#E8E8E8") : QColor("#1E1E1E"),
                dark ? QColor("#F2F2F2") : QColor("#111111"),
                dark ? QColor("#FFFFFF") : QColor("#000000"),
                dark ? QColor("#4A4A4A") : QColor("#D2D2D2"),
                dark ? QColor("#B0B0B0") : QColor("#5E5E5E"), dark};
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
