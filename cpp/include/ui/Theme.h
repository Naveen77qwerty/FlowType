#pragma once

#include <QApplication>
#include <QPushButton>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QHBoxLayout>
#include <QPalette>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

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

/// The system's body text size in pixels: what text size 0 ("Default") keeps.
inline qreal systemTextPx() {
    const QFont font = QApplication::font();
    if (font.pixelSize() > 0) {
        return font.pixelSize();
    }
    const QScreen *screen = QGuiApplication::primaryScreen();
    return font.pointSizeF() * (screen ? screen->logicalDotsPerInchY() : 96.0) / 72.0;
}

/// How much every font grows so body text is `textSizePx` pixels high (headings keep their proportion); 0 keeps the
/// system's size.
inline qreal textScale(int textSizePx) {
    return textSizePx > 0 ? textSizePx / systemTextPx() : 1.0;
}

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

/// The corners and spacing of every card and control ("Corners" and "Spacing" in settings). Set by MainWindow from the
/// saved settings.
enum class Corners { Rounded, Square };
enum class Density { Comfortable, Compact };

inline Corners& activeCorners() {
    static Corners corners = Corners::Rounded;
    return corners;
}

inline Density& activeDensity() {
    static Density density = Density::Comfortable;
    return density;
}

/// A corner radius from the design, as the chosen corner style draws it.
inline int cornerRadius(int rounded) { return activeCorners() == Corners::Square ? 0 : rounded; }

/// A gap, margin, padding or control height from the design, at the chosen spacing: Compact takes two thirds of it.
inline int spaced(int comfortable) {
    return activeDensity() == Density::Compact ? (comfortable * 2 + 1) / 3 : comfortable;
}

/// `sheet` with every border-radius, padding and min-height redrawn for the chosen corners and spacing. Each value keeps
/// its design size in a comment beside it ("border-radius: 0px/*design:14px*/"), so a sheet can be shaped again and
/// again, square and back to rounded, without losing it. Every style sheet in the app goes through this.
inline QString shaped(const QString& sheet) {
    static const QRegularExpression declaration(QStringLiteral(
        R"((?<![\w-])(border-radius|padding|min-height)\s*:\s*([^;}]*?)\s*(?:/\*design:([^*]*)\*/)?\s*(?=[;}]|$))"));
    QString result;
    qsizetype done = 0;
    for (auto it = declaration.globalMatch(sheet); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        const bool radius = match.captured(1) == QLatin1String("border-radius");
        const QString design = match.capturedStart(3) >= 0 ? match.captured(3) : match.captured(2);
        QStringList values;
        for (const QString& part : design.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            bool isNumber = false;
            const int pixels = QString(part).remove(QStringLiteral("px")).toInt(&isNumber);
            values << (isNumber ? QStringLiteral("%1px").arg(radius ? cornerRadius(pixels) : spaced(pixels)) : part);
        }
        result += sheet.mid(done, match.capturedStart() - done);
        result += QStringLiteral("%1: %2/*design:%3*/").arg(match.captured(1), values.join(QLatin1Char(' ')), design);
        done = match.capturedEnd();
    }
    return result + sheet.mid(done);
}

inline QString cardStyleSheet(const QString& selector, int padding = 14, int radius = metrics::cardRadius,
                              bool emphasised = false) {
    // The emphasised card keeps the same box size (2 px border either way) so highlighting never shifts the layout.
    return shaped(QStringLiteral("%1 { background: palette(base); border: 2px solid %4; border-radius: %2px; padding: %3px; }")
        .arg(selector).arg(radius).arg(padding)
        .arg(emphasised ? QStringLiteral("palette(highlight)") : QStringLiteral("palette(mid)")));
}

/// The one push-button look, applied to the whole page stack. Every state has its own face: hover lifts the button,
/// pressed and keyboard focus fill it (focus is unmistakable), a button with the dynamic property primary=true is the
/// page's main action (filled, bold), and a disabled button has a dashed border so it reads as disabled without
/// relying on colour alone.
inline QString focusButtonStyleSheet() {
    return shaped(QStringLiteral(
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
        "border-color: palette(mid); }"));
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
    return shaped(QStringLiteral(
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
        .arg(rest, focused));
}

/// Pop-up menus (the keyboard's quick settings) in the same card look as a selection menu's list: rounded, a border,
/// entries that fill with the highlight under the pointer or keyboard, a tick on the chosen entry, thin separators.
inline QString menuStyleSheet(const QPalette& palette) {
    const QString tick = tickImage(palette.color(QPalette::Text));
    const QString tickSelected = tickImage(palette.color(QPalette::HighlightedText));
    // An entry's left padding holds the tick, so it keeps its size whatever the spacing.
    return shaped(QStringLiteral(
        "QMenu { background: palette(base); color: palette(text); border: 2px solid palette(mid); "
        "border-radius: 10px; padding: 6px; }"
        "QMenu::item { padding: 6px 16px; padding-left: 32px; border-radius: 6px; min-height: 20px; }"
        "QMenu::item:selected { background: palette(highlight); color: palette(highlighted-text); }"
        "QMenu::item:disabled { color: palette(mid); }"
        "QMenu::separator { height: 1px; background: palette(mid); margin: 6px 8px; }"
        "QMenu::indicator { width: 16px; height: 16px; left: 8px; }"
        "QMenu::indicator:exclusive:checked, QMenu::indicator:non-exclusive:checked { image: url(%1); }"
        "QMenu::indicator:exclusive:checked:selected, QMenu::indicator:non-exclusive:checked:selected "
        "{ image: url(%2); }")
        .arg(tick, tickSelected));
}

/// Text boxes, lists and check boxes: the same border, radius and highlight-on-focus as the buttons and menus.
inline QString inputStyleSheet(const QPalette& palette) {
    const QString tick = tickImage(palette.color(QPalette::HighlightedText));
    return shaped(QStringLiteral(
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
        .arg(tick));
}

/// Slim scroll bars: a thin rounded handle on a clear track, no arrow buttons. The handle lightens on hover and takes
/// the highlight while dragged. Applied with the button look to the whole page stack.
inline QString scrollBarStyleSheet() {
    return shaped(QStringLiteral(
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }"
        "QScrollBar:horizontal { background: transparent; height: 8px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: palette(midlight); border-radius: 4px; min-height: 36px; }"
        "QScrollBar::handle:horizontal { background: palette(midlight); border-radius: 4px; min-width: 36px; }"
        "QScrollBar::handle:hover { background: palette(light); }"
        "QScrollBar::handle:pressed { background: palette(highlight); }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: none; }"));
}

/// Every control's look in one style sheet, applied once to the whole page stack so that no page can drift from it.
inline QString controlStyleSheet(const QPalette& palette) {
    return focusButtonStyleSheet() + comboBoxStyleSheet(palette) + menuStyleSheet(palette) + inputStyleSheet(palette) +
           scrollBarStyleSheet();
}

/// Marks `button` as its page's main action (see focusButtonStyleSheet()).
inline void setPrimary(QPushButton* button) { button->setProperty("primary", true); }

inline QString groupBoxStyleSheet() {
    return shaped(QStringLiteral(
        "QGroupBox { border: 1px solid palette(mid); border-radius: 12px; margin-top: 8px; padding: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }"));
}

inline QString compactGroupBoxStyleSheet() {
    return shaped(QStringLiteral(
        "QGroupBox { border: 1px solid palette(mid); border-radius: 10px; margin-top: 6px; padding: 2px 8px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }"));
}

inline QString progressLineStyleSheet() {
    return shaped(QStringLiteral(
        "QProgressBar { border: 0; border-radius: 2px; background: palette(mid); }"
        "QProgressBar::chunk { border-radius: 2px; background: palette(highlight); }"));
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
    /// Text drawn on a `target` fill (the next key).
    QColor onTarget;
};

/// The look of the whole app. Monochrome (the default) uses only shades of grey; Color is the original teal, green and
/// red look; the rest are themes with their own light and dark palettes (see themeSpec()). Set by MainWindow from the
/// saved settings; every painted widget reads it through fromPalette().
enum class ColorScheme { Monochrome, Color, Paper, Ocean, Forest, Plum, HighContrast };

inline ColorScheme& activeScheme() {
    static ColorScheme scheme = ColorScheme::Monochrome;
    return scheme;
}

/// One theme as settings offers it. `id` is what a profile saves; domain::kColorSchemes lists the same ids.
struct ThemeInfo {
    ColorScheme scheme;
    const char* id;
    const char* name;
};

inline constexpr std::array<ThemeInfo, 7> themes{{
    {ColorScheme::Monochrome, "monochrome", "Monochrome"},
    {ColorScheme::Color, "color", "Teal"},
    {ColorScheme::Paper, "paper", "Paper"},
    {ColorScheme::Ocean, "ocean", "Ocean"},
    {ColorScheme::Forest, "forest", "Forest"},
    {ColorScheme::Plum, "plum", "Plum"},
    {ColorScheme::HighContrast, "contrast", "High contrast"},
}};

/// The scheme a saved id names. An unknown id is Monochrome.
inline ColorScheme schemeFromId(std::string_view id) {
    for (const ThemeInfo& theme : themes) {
        if (id == theme.id) {
            return theme.scheme;
        }
    }
    return ColorScheme::Monochrome;
}

/// The colours of one theme in one appearance. The palette's other roles (light and dark edges, disabled text) and the
/// typing tokens' surfaces are worked out from these.
struct ThemeColors {
    QColor window, base, text, button, mid, highlight;
    QColor correct, incorrect, incorrectBackground, pending, keyText;
};

/// A theme with its own palettes. Every text colour reads at WCAG AA or better on what it is drawn on, the highlight
/// takes white text in light and black in dark, and the finger colours keep key letters readable on tinted keys.
struct ThemeSpec {
    ThemeColors light;
    ThemeColors dark;
    std::array<QColor, 5> fingers;  // pinky, ring, middle, index, thumb
};

/// The palettes of the themes that have them; null for Monochrome and Color, which keep their original definitions.
inline const ThemeSpec* themeSpec(ColorScheme scheme) {
    using C = QColor;
    // Warm paper and ink, with a rust accent.
    static const ThemeSpec paper{
        {C("#F3ECDF"), C("#FBF7EF"), C("#2B2118"), C("#E9DFCD"), C("#B9A88E"), C("#9A3B1C"),
         C("#2E5A27"), C("#A11D17"), C("#F5D3C9"), C("#6A5A48"), C("#3E3226")},
        {C("#1D1915"), C("#26211B"), C("#EDE3D3"), C("#332B23"), C("#6A5C4C"), C("#E39A6E"),
         C("#A9D69B"), C("#FFA393"), C("#5A2219"), C("#C6B8A4"), C("#DACEBC")},
        {C("#C88D79"), C("#BC9724"), C("#8DA258"), C("#849EAE"), C("#B1957C")}};
    // Cool slate and sea blue.
    static const ThemeSpec ocean{
        {C("#EDF3F8"), C("#FFFFFF"), C("#12263A"), C("#DBE7F0"), C("#9DB4C7"), C("#1D65A6"),
         C("#17663A"), C("#B42318"), C("#FDE2DF"), C("#4A6075"), C("#2A4158")},
        {C("#0F1B26"), C("#162533"), C("#E2ECF5"), C("#1F3243"), C("#45627B"), C("#5DB2F0"),
         C("#80DCA1"), C("#FF9E94"), C("#5B1F1B"), C("#A3B8CB"), C("#CBD9E6")},
        {C("#9387CF"), C("#4298D2"), C("#20A29D"), C("#C9890D"), C("#8193A1")}};
    // Leaf greens and a pine accent.
    static const ThemeSpec forest{
        {C("#EEF3EB"), C("#FBFDF9"), C("#1C2A1E"), C("#DEE6D8"), C("#A3B39C"), C("#2D6A4A"),
         C("#2A651E"), C("#A8231B"), C("#F8DDD8"), C("#4F5F50"), C("#2E3D30")},
        {C("#131A15"), C("#1A231C"), C("#E3EDE1"), C("#25302A"), C("#4E6152"), C("#7DC79A"),
         C("#A8E3A2"), C("#FF9F92"), C("#5A2320"), C("#A9B9A8"), C("#CFDCCD")},
        {C("#A184AE"), C("#5F94B4"), C("#699A55"), C("#BB8725"), C("#9E8D75")}};
    // Soft violet greys and a plum accent.
    static const ThemeSpec plum{
        {C("#F5F1F7"), C("#FFFFFF"), C("#261A2E"), C("#E9E0EF"), C("#B5A5C2"), C("#6A3D9E"),
         C("#1F6A38"), C("#B0241D"), C("#FADCDA"), C("#5E4F6B"), C("#3A2C45")},
        {C("#19141F"), C("#221A2A"), C("#EDE5F3"), C("#2E2438"), C("#5D4D6E"), C("#BA9AF5"),
         C("#90E0A9"), C("#FFA0AE"), C("#5C1F2E"), C("#B5A7C4"), C("#D8CCE4")},
        {C("#CF5E81"), C("#5C81B8"), C("#498D75"), C("#A97B1E"), C("#8D789B")}};
    // Black and white with the strongest accent each way: deep blue on white, yellow on black.
    static const ThemeSpec contrast{
        {C("#FFFFFF"), C("#FFFFFF"), C("#000000"), C("#FFFFFF"), C("#000000"), C("#0B3FCC"),
         C("#00561A"), C("#A30000"), C("#FFD9D9"), C("#333333"), C("#000000")},
        {C("#000000"), C("#000000"), C("#FFFFFF"), C("#000000"), C("#FFFFFF"), C("#FFE600"),
         C("#7CFF9E"), C("#FF9090"), C("#4D0000"), C("#D9D9D9"), C("#FFFFFF")},
        {C("#ED729F"), C("#489EEA"), C("#48AD4D"), C("#B69402"), C("#AB9087")}};
    switch (scheme) {
        case ColorScheme::Paper: return &paper;
        case ColorScheme::Ocean: return &ocean;
        case ColorScheme::Forest: return &forest;
        case ColorScheme::Plum: return &plum;
        case ColorScheme::HighContrast: return &contrast;
        case ColorScheme::Monochrome:
        case ColorScheme::Color: break;
    }
    return nullptr;
}

/// `a` moved toward `b` by `amount` (0 is `a`, 1 is `b`).
inline QColor blend(const QColor& a, const QColor& b, double amount) {
    return QColor::fromRgbF(static_cast<float>(a.redF() + (b.redF() - a.redF()) * amount),
                            static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * amount),
                            static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * amount));
}

/// WCAG contrast ratio of two colours, from 1 (the same) to 21 (black on white).
inline double contrastRatio(const QColor& a, const QColor& b) {
    const auto luminance = [](const QColor& c) {
        const auto linear = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(c.redF()) + 0.7152 * linear(c.greenF()) + 0.0722 * linear(c.blueF());
    };
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

/// Black or white, whichever reads better on `background`.
inline QColor readableOn(const QColor& background) {
    return contrastRatio(Qt::black, background) >= contrastRatio(Qt::white, background) ? QColor(Qt::black)
                                                                                        : QColor(Qt::white);
}

/// The accent the learner chose for the whole app: buttons, focus, selections and the next key. Invalid means the
/// theme's own. Set by MainWindow from the saved settings; it wins in every theme, Monochrome included, as a chosen
/// finger accent does.
inline QColor& customAccent() {
    static QColor accent;
    return accent;
}

/// Makes `accent` the palette's highlight (and link colour), with black or white text on it, whichever reads.
inline void setAccent(QPalette& palette, const QColor& accent) {
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::Highlight, accent);
        palette.setColor(group, QPalette::HighlightedText, readableOn(accent));
        palette.setColor(group, QPalette::Link, accent);
        palette.setColor(group, QPalette::LinkVisited, accent);
    }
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

/// The palette of a theme from themeSpec() in one appearance.
inline QPalette themePalette(const ThemeColors& c, bool dark) {
    const QColor disabled = blend(c.text, c.window, 0.5);
    QPalette palette;
    palette.setColor(QPalette::Window, c.window);
    palette.setColor(QPalette::WindowText, c.text);
    palette.setColor(QPalette::Base, c.base);
    palette.setColor(QPalette::AlternateBase, c.window);
    palette.setColor(QPalette::Text, c.text);
    palette.setColor(QPalette::Button, c.button);
    palette.setColor(QPalette::ButtonText, c.text);
    palette.setColor(QPalette::BrightText, dark ? QColor(Qt::white) : QColor(Qt::black));
    palette.setColor(QPalette::ToolTipBase, c.base);
    palette.setColor(QPalette::ToolTipText, c.text);
    palette.setColor(QPalette::PlaceholderText, disabled);
    palette.setColor(QPalette::Light, dark ? blend(c.button, c.text, 0.15) : c.base);
    palette.setColor(QPalette::Midlight, blend(c.button, c.mid, 0.3));
    palette.setColor(QPalette::Mid, c.mid);
    palette.setColor(QPalette::Dark, dark ? blend(c.window, Qt::black, 0.45) : blend(c.mid, c.text, 0.3));
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Highlight, c.highlight);
    palette.setColor(QPalette::HighlightedText, dark ? QColor(Qt::black) : QColor(Qt::white));
    palette.setColor(QPalette::Link, c.highlight);
    palette.setColor(QPalette::LinkVisited, c.highlight);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, disabled);
    }
    return palette;
}

/// The palette for an explicit light or dark appearance. A theme from themeSpec() uses its own; Monochrome and Color
/// share neutral greys and differ only in the highlight: grey in Monochrome, the teal accent in Color.
inline QPalette appearancePalette(bool dark, ColorScheme scheme) {
    if (const ThemeSpec* spec = themeSpec(scheme)) {
        return themePalette(dark ? spec->dark : spec->light, dark);
    }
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

/// The palette the app uses for a scheme in an appearance ("system", "light" or "dark"), before any accent the learner
/// chose. With the system appearance Color keeps the system palette and Monochrome the same palette in greys, so no
/// system accent survives in a monochrome app; the other themes use their own palette for the system's light or dark.
inline QPalette lookPalette(const QString& appearance, ColorScheme scheme, const QPalette& system = systemPalette()) {
    const bool explicitAppearance = appearance == QLatin1String("light") || appearance == QLatin1String("dark");
    const QPalette base = explicitAppearance ? appearancePalette(appearance == QLatin1String("dark"), scheme)
                          : themeSpec(scheme) ? appearancePalette(system.color(QPalette::Window).lightness() < 128, scheme)
                                              : system;
    return scheme == ColorScheme::Monochrome ? grayscale(base) : base;
}

/// The active scheme's own tokens, before any accent the learner chose. fromPalette() sets onTarget.
inline Tokens schemeTokens(bool dark) {
    if (const ThemeSpec* spec = themeSpec(activeScheme())) {
        const ThemeColors& c = dark ? spec->dark : spec->light;
        return {c.window, c.base, dark ? c.button : c.base, c.keyText, c.highlight, c.correct, c.incorrect,
                c.incorrectBackground, c.pending, dark, QColor()};
    }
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
                dark ? QColor("#B0B0B0") : QColor("#5E5E5E"), dark, QColor()};
    }
    return {dark ? QColor("#1C2127") : QColor("#F6F7F9"),
            dark ? QColor("#242B33") : QColor("#FFFFFF"),
            dark ? QColor("#2E3640") : QColor("#FFFFFF"),
            dark ? QColor("#C9D1D9") : QColor("#3B4350"),
            dark ? QColor("#2FB5A3") : QColor("#0E8C7C"),
            dark ? QColor(125, 226, 150) : QColor(17, 110, 47),
            dark ? QColor(255, 138, 138) : QColor(175, 25, 25),
            dark ? QColor(90, 28, 28) : QColor(255, 224, 224),
            dark ? QColor(175, 182, 194) : QColor(95, 102, 114), dark, QColor()};
}

inline Tokens fromPalette(const QPalette& palette) {
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    Tokens tokens = schemeTokens(dark);
    tokens.onTarget = dark ? QColor(Qt::black) : QColor(Qt::white);
    if (customAccent().isValid()) {
        tokens.target = customAccent();
        tokens.onTarget = readableOn(customAccent());
    }
    return tokens;
}

}  // namespace typing::ui::theme
