#include "ui/Theme.h"

#include <QApplication>
#include <QFont>
#include <QLabel>
#include <QLayout>
#include <QPalette>
#include <QScrollArea>

#include <cassert>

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

void testTokensKeepTextReadable() {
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
    const auto hc = theme::fromPalette(dark, true);
    assert(hc.incorrect == QColor(Qt::yellow) && hc.correct == QColor(Qt::white));
}

void testStyleSheetsNeverFixTextSize() {
    const QString sheets[] = {theme::cardStyleSheet(QStringLiteral("QLabel")), theme::groupBoxStyleSheet(),
                              theme::compactGroupBoxStyleSheet(), theme::progressLineStyleSheet()};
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
    testTokensKeepTextReadable();
    testStyleSheetsNeverFixTextSize();
    testTextRolesFormAScale();
    testColumnHasFixedMarginsAndScrolls();
    return 0;
}
