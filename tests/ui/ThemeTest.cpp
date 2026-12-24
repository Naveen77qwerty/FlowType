#include "domain/UserProfile.h"
#include "ui/FingerColors.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QFont>
#include <QLabel>
#include <QLayout>
#include <QPalette>
#include <QScrollArea>

#include <cassert>
#include <array>
#include <set>

namespace theme = typing::ui::theme;

namespace {

double contrast(const QColor &a, const QColor &b) {
    const auto lum = [](const QColor &c) {
        const auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
    };
    const double la = lum(a), lb = lum(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

bool isGray(const QColor &c) { return c.red() == c.green() && c.green() == c.blue(); }

QPalette lightPalette() {
    QPalette light;
    light.setColor(QPalette::Window, Qt::white);
    return light;
}

QPalette darkPalette() {
    QPalette dark;
    dark.setColor(QPalette::Window, QColor("#1C2127"));
    return dark;
}

/// Colour, accent, corner and spacing state is global; every test puts it back as it found it.
struct SchemeGuard {
    theme::ColorScheme saved = theme::activeScheme();
    std::array<QColor, 5> accents = typing::ui::customFingerAccents();
    QColor accent = theme::customAccent();
    theme::Corners corners = theme::activeCorners();
    theme::Density density = theme::activeDensity();
    ~SchemeGuard() {
        theme::activeScheme() = saved;
        typing::ui::customFingerAccents() = accents;
        theme::customAccent() = accent;
        theme::activeCorners() = corners;
        theme::activeDensity() = density;
    }
};

void testMonochromeHasNoColourAnywhere() {
    SchemeGuard guard;
    theme::activeScheme() = theme::ColorScheme::Monochrome;
    for (const QPalette &pal : {lightPalette(), darkPalette()}) {
        const auto t = theme::fromPalette(pal);
        for (const QColor &colour : {t.surface, t.card, t.keyCap, t.keyText, t.target, t.correct, t.incorrect,
                                     t.incorrectBackground, t.pending}) {
            assert(isGray(colour));
        }
        // Right and wrong stay apart without colour: wrong sits on its own tinted background.
        assert(t.incorrectBackground != t.card && t.correct != t.incorrect);
        assert(contrast(t.correct, t.card) >= 4.5 && contrast(t.incorrect, t.incorrectBackground) >= 4.5);
        assert(contrast(t.pending, t.card) >= 4.5 && contrast(t.keyText, t.keyCap) >= 4.5);
        assert(contrast(t.target, t.keyCap) >= 3.0);  // the next key stands out from a plain key
    }
    // Every finger has its own shade, all grey.
    std::set<QRgb> shades;
    for (auto finger : {typing::application::Finger::Pinky, typing::application::Finger::Ring,
                        typing::application::Finger::Middle, typing::application::Finger::Index,
                        typing::application::Finger::Thumb}) {
        assert(isGray(typing::ui::fingerColor(finger)));
        shades.insert(typing::ui::fingerColor(finger).rgb());
    }
    assert(shades.size() == 5);
}

void testColorSchemeKeepsTheOriginalLook() {
    SchemeGuard guard;
    theme::activeScheme() = theme::ColorScheme::Color;
    for (const QPalette &pal : {lightPalette(), darkPalette()}) {
        const auto t = theme::fromPalette(pal);
        assert(!isGray(t.target) && !isGray(t.correct) && !isGray(t.incorrect));
        assert(contrast(t.correct, t.card) >= 4.5 && contrast(t.incorrect, t.incorrectBackground) >= 4.5);
    }
    assert(typing::ui::fingerColor(typing::application::Finger::Index) == QColor("#EDC948"));
}

void testCustomFingerAccentWinsInEveryScheme() {
    SchemeGuard guard;
    for (auto scheme : {theme::ColorScheme::Monochrome, theme::ColorScheme::Color}) {
        theme::activeScheme() = scheme;
        const QColor before = typing::ui::fingerColor(typing::application::Finger::Ring);
        typing::ui::customFingerAccents()[1] = QColor("#ff0000");
        assert(typing::ui::fingerColor(typing::application::Finger::Ring) == QColor("#ff0000"));
        assert(typing::ui::fingerColor(typing::application::Finger::Index) != QColor("#ff0000"));  // only that finger
        typing::ui::customFingerAccents()[1] = QColor();  // an invalid colour means "use the scheme's colour"
        assert(typing::ui::fingerColor(typing::application::Finger::Ring) == before);
    }
}

void testGrayscalePaletteRemovesAllColour() {
    QPalette colourful;
    colourful.setColor(QPalette::Highlight, QColor("#1E90FF"));
    colourful.setColor(QPalette::Link, QColor("#FF00FF"));
    colourful.setColor(QPalette::Disabled, QPalette::Text, QColor("#00FF00"));
    colourful.setColor(QPalette::Window, QColor("#1C2127"));
    const QPalette gray = theme::grayscale(colourful);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        for (int role = 0; role < QPalette::NColorRoles; ++role) {
            assert(isGray(gray.color(group, static_cast<QPalette::ColorRole>(role))));
        }
    }
    // Lightness survives, so a dark theme stays dark.
    assert(gray.color(QPalette::Window).lightness() < 128);
    assert(gray.color(QPalette::Highlight).lightness() > 40 && gray.color(QPalette::Highlight).lightness() < 200);
}

void testTokensKeepTextReadable() {
    SchemeGuard guard;
    theme::activeScheme() = theme::ColorScheme::Color;
    QPalette light;
    light.setColor(QPalette::Window, Qt::white);
    QPalette dark;
    dark.setColor(QPalette::Window, QColor("#1C2127"));
    for (const QPalette &pal : {light, dark}) {
        const auto t = theme::fromPalette(pal);
        assert(t.dark == (pal.color(QPalette::Window).lightness() < 128));
        // WCAG AA for normal text on the card, for every state used in the typing views.
        assert(contrast(t.correct, t.card) >= 4.5);
        assert(contrast(t.incorrect, t.incorrectBackground) >= 4.5);
        assert(contrast(t.pending, t.card) >= 4.5);
        assert(contrast(t.keyText, t.keyCap) >= 4.5);
    }
}

// Every theme with its own palette reads at WCAG AA or better, light and dark, in the window and in the typing views.
void testEveryThemeIsReadable() {
    SchemeGuard guard;
    int checked = 0;
    for (const theme::ThemeInfo &info : theme::themes) {
        if (theme::themeSpec(info.scheme) == nullptr) {
            continue;  // Monochrome and Color: covered above
        }
        theme::activeScheme() = info.scheme;
        for (bool dark : {false, true}) {
            const QPalette pal = theme::appearancePalette(dark, info.scheme);
            const auto t = theme::fromPalette(pal);
            assert(t.dark == dark);
            assert(contrast(pal.color(QPalette::Text), pal.color(QPalette::Base)) >= 7.0);
            assert(contrast(pal.color(QPalette::WindowText), pal.color(QPalette::Window)) >= 7.0);
            assert(contrast(pal.color(QPalette::ButtonText), pal.color(QPalette::Button)) >= 4.5);
            assert(contrast(pal.color(QPalette::HighlightedText), pal.color(QPalette::Highlight)) >= 4.5);
            assert(contrast(t.correct, t.card) >= 4.5 && contrast(t.incorrect, t.incorrectBackground) >= 4.5);
            assert(contrast(t.pending, t.card) >= 4.5 && contrast(t.keyText, t.keyCap) >= 4.5);
            assert(contrast(t.target, t.keyCap) >= 3.0 && contrast(t.onTarget, t.target) >= 4.5);
        }
        std::set<QRgb> fingers;
        for (auto finger : {typing::application::Finger::Pinky, typing::application::Finger::Ring,
                            typing::application::Finger::Middle, typing::application::Finger::Index,
                            typing::application::Finger::Thumb}) {
            fingers.insert(typing::ui::fingerColor(finger).rgb());
        }
        assert(fingers.size() == 5);
        ++checked;
    }
    assert(checked == 5);
}

// Key labels stay readable on the keyboard's finger tints in every theme, light and dark, on a lesson key's brighter
// tint too, and on any finger accent the learner picks.
void testKeyLabelsReadOnEveryTint() {
    SchemeGuard guard;
    using typing::application::Finger;
    const std::array fingers{Finger::Pinky, Finger::Ring, Finger::Middle, Finger::Index, Finger::Thumb};
    const auto check = [](const theme::Tokens &t, const QColor &tint) {
        for (const QColor &fill : {typing::ui::tintedKeyFill(tint, t), typing::ui::tintedKeyFill(tint, t).lighter(115)}) {
            assert(contrast(typing::ui::keyLabelColor(fill, t), fill) >= 4.5);
        }
    };
    for (const theme::ThemeInfo &info : theme::themes) {
        theme::activeScheme() = info.scheme;
        for (bool dark : {false, true}) {
            const auto t = theme::fromPalette(theme::appearancePalette(dark, info.scheme));
            for (Finger finger : fingers) {
                check(t, typing::ui::fingerColor(finger));
            }
            for (const char *picked : {"#FFFF00", "#808080", "#0000FF", "#FF0000", "#00C0C0"}) {
                check(t, QColor(picked));
            }
        }
    }
}

// The settings page offers exactly the themes a profile can save, under the same ids.
void testThemeIdsMatchTheSavedOnes() {
    assert(theme::themes.size() == typing::domain::kColorSchemes.size());
    for (std::size_t i = 0; i < theme::themes.size(); ++i) {
        assert(theme::themes[i].id == typing::domain::kColorSchemes[i]);
        assert(theme::schemeFromId(theme::themes[i].id) == theme::themes[i].scheme);
    }
    assert(theme::schemeFromId("neon") == theme::ColorScheme::Monochrome);
}

// A chosen accent replaces the theme's in every theme, with black or white text on it, whichever reads.
void testChosenAccentWinsWithReadableText() {
    SchemeGuard guard;
    for (const theme::ThemeInfo &info : theme::themes) {
        theme::activeScheme() = info.scheme;
        theme::customAccent() = QColor("#FFD000");
        for (const QPalette &pal : {lightPalette(), darkPalette()}) {
            const auto t = theme::fromPalette(pal);
            assert(t.target == QColor("#FFD000") && t.onTarget == QColor(Qt::black));
        }
    }
    theme::customAccent() = QColor("#202060");
    assert(theme::fromPalette(lightPalette()).onTarget == QColor(Qt::white));
    QPalette palette;
    theme::setAccent(palette, QColor("#202060"));
    assert(palette.color(QPalette::Highlight) == QColor("#202060"));
    assert(palette.color(QPalette::HighlightedText) == QColor(Qt::white));
    theme::customAccent() = QColor();
    theme::activeScheme() = theme::ColorScheme::Color;
    assert(theme::fromPalette(lightPalette()).target == QColor("#0E8C7C"));  // no accent: the theme's own
}

// Corners and spacing redraw a style sheet's radii, paddings and control heights, and a shaped sheet can be shaped
// again either way without losing its design sizes.
void testShapedFollowsCornersAndSpacing() {
    SchemeGuard guard;
    const QString sheet = QStringLiteral(
        "QPushButton { border-radius: 10px; padding: 6px 14px; min-height: 28px; } QMenu::item { padding-left: 32px; }");
    theme::activeCorners() = theme::Corners::Rounded;
    theme::activeDensity() = theme::Density::Comfortable;
    const QString design = theme::shaped(sheet);
    assert(design.contains(QStringLiteral("border-radius: 10px")) && design.contains(QStringLiteral("padding: 6px 14px")));
    assert(design.contains(QStringLiteral("min-height: 28px")));

    theme::activeCorners() = theme::Corners::Square;
    theme::activeDensity() = theme::Density::Compact;
    const QString small = theme::shaped(design);
    assert(small.contains(QStringLiteral("border-radius: 0px")) && small.contains(QStringLiteral("padding: 4px 9px")));
    assert(small.contains(QStringLiteral("min-height: 19px")));
    assert(small.contains(QStringLiteral("padding-left: 32px")));  // only the properties named are shaped
    assert(theme::shaped(small) == small);                         // shaping twice changes nothing
    assert(theme::shaped(QStringLiteral("padding: 12px")) == QStringLiteral("padding: 8px/*design:12px*/"));

    theme::activeCorners() = theme::Corners::Rounded;
    theme::activeDensity() = theme::Density::Comfortable;
    assert(theme::shaped(small) == design);  // and back again
    assert(theme::cornerRadius(14) == 14 && theme::spaced(12) == 12);
}

void testStyleSheetsNeverFixTextSize() {
    const QString sheets[] = {theme::cardStyleSheet(QStringLiteral("QLabel")), theme::groupBoxStyleSheet(), theme::scrollBarStyleSheet(), theme::comboBoxStyleSheet(QPalette()),
                              theme::compactGroupBoxStyleSheet(), theme::progressLineStyleSheet(),
                              theme::focusButtonStyleSheet(), theme::menuStyleSheet(QPalette()),
                              theme::inputStyleSheet(QPalette()), theme::controlStyleSheet(QPalette())};
    for (const QString &sheet : sheets) {
        assert(!sheet.contains(QStringLiteral("font-size")));
        assert(!sheet.isEmpty());
    }
    assert(theme::cardStyleSheet(QStringLiteral("QFrame#x"), 20, 8).contains(QStringLiteral("border-radius: 8px")));
}

void testTextRolesFormAScale() {
    QLabel title, heading, sub;
    theme::setTextRole(&title, theme::TextRole::Title);
    theme::setTextRole(&heading, theme::TextRole::Heading);
    theme::setTextRole(&sub, theme::TextRole::Subheading);
    assert(title.font().pointSize() > heading.font().pointSize());
    assert(heading.font().pointSize() > sub.font().pointSize());
    assert(title.font().bold() && heading.font().bold() && sub.font().bold());
}

// Margins that follow the window width would feed back into the minimum width and grow the window.
void testColumnHasFixedMarginsAndScrolls() {
    QWidget page;
    QVBoxLayout *column = theme::makeCenteredColumn(&page);
    column->addWidget(new QLabel(QStringLiteral("x")));
    assert(column->contentsMargins().left() == theme::metrics::pageMarginX);
    assert(page.findChild<QScrollArea *>(QStringLiteral("pageScrollArea")) != nullptr);
    auto *body = page.findChild<QWidget *>(QStringLiteral("contentColumn"));
    assert(body != nullptr && body->maximumWidth() == theme::metrics::columnWidth);
    const int before = page.minimumSizeHint().width();
    page.resize(2400, 900);
    page.show();
    assert(page.minimumSizeHint().width() == before);
    assert(column->contentsMargins().left() == theme::metrics::pageMarginX);
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testMonochromeHasNoColourAnywhere();
    testColorSchemeKeepsTheOriginalLook();
    testCustomFingerAccentWinsInEveryScheme();
    testGrayscalePaletteRemovesAllColour();
    testTokensKeepTextReadable();
    testEveryThemeIsReadable();
    testKeyLabelsReadOnEveryTint();
    testThemeIdsMatchTheSavedOnes();
    testChosenAccentWinsWithReadableText();
    testShapedFollowsCornersAndSpacing();
    testStyleSheetsNeverFixTextSize();
    testTextRolesFormAScale();
    testColumnHasFixedMarginsAndScrolls();
    return 0;
}
