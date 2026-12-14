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

/// Colour and accent state is global; every test puts it back as it found it.
struct SchemeGuard {
    theme::ColorScheme saved = theme::activeScheme();
    std::array<QColor, 5> accents = typing::ui::customFingerAccents();
    ~SchemeGuard() {
        theme::activeScheme() = saved;
        typing::ui::customFingerAccents() = accents;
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
    testStyleSheetsNeverFixTextSize();
    testTextRolesFormAScale();
    testColumnHasFixedMarginsAndScrolls();
    return 0;
}
