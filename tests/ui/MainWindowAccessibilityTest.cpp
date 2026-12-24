#include "application/KeyboardLayout.h"
#include "application/ProgressService.h"
#include "ui/MainWindow.h"
#include "ui/LiveTypingWidget.h"
#include "ui/FingerColors.h"
#include "ui/PracticeView.h"
#include "ui/SettingsView.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QTimer>
#include <QMenu>
#include <QAction>
#include <QCheckBox>
#include <QFontDatabase>
#include <QComboBox>
#include <QLineEdit>
#include <QKeyEvent>
#include <QListWidget>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QFile>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QTest>
#include <QToolButton>

#include <algorithm>
#include <QElapsedTimer>
#include <QImage>
#include <cassert>
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

namespace {

/// One control look everywhere: every visible push button and every visible selection menu (combo box) on a page is the
/// same height, and there are no other kinds of clickable button (a tool button would not carry the shared style).
void assertButtonsConsistent(MainWindow &window, const char *page) {
    QApplication::processEvents();
    int smallest = 100000;
    int tallest = 0;
    QString shortest;
    QString tallestText;
    std::vector<std::pair<QString, int>> controls;
    for (auto *button : window.findChildren<QPushButton *>()) {
        if (button->isVisible()) {
            controls.emplace_back(button->text(), button->height());
        }
    }
    for (auto *combo : window.findChildren<QComboBox *>()) {
        if (combo->isVisible()) {
            controls.emplace_back(QStringLiteral("menu '%1'").arg(combo->accessibleName()), combo->height());
        }
    }
    for (const auto &[name, height] : controls) {
        if (height < smallest) {
            smallest = height;
            shortest = name;
        }
        if (height > tallest) {
            tallest = height;
            tallestText = name;
        }
    }
    bool ok = tallest - smallest <= 1;
    if (!ok) {
        std::fprintf(stderr, "%s: buttons differ in height: '%s' is %dpx, '%s' is %dpx\n", page,
                     shortest.toLocal8Bit().constData(), smallest, tallestText.toLocal8Bit().constData(), tallest);
    }
    for (auto *toolButton : window.findChildren<QToolButton *>()) {
        if (toolButton->isVisible()) {
            std::fprintf(stderr, "%s: '%s' is a QToolButton, not a push button\n", page,
                         toolButton->text().toLocal8Bit().constData());
            ok = false;
        }
    }
    assert(ok);
}

/// Pixels whose channels differ by more than anti-aliasing could explain.
int colouredPixels(const QImage &image) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            count += std::max({c.red(), c.green(), c.blue()}) - std::min({c.red(), c.green(), c.blue()}) > 24 ? 1 : 0;
        }
    }
    return count;
}

/// A selection menu looks like the buttons: a flat face with a drawn arrow at its right end, and no separate
/// drop-down box (the default style puts a bevelled box there).
void assertMenuLooksLikeAButton(QComboBox *combo, const char *what) {
    QApplication::processEvents();
    const QImage image = combo->grab().toImage();
    const int w = image.width();
    const QRgb face = image.pixel(w - 20, 6);  // face colour, above where the text and the arrow are
    int arrowPixels = 0;
    for (int y = 14; y < 30; ++y) {
        for (int x = w - 30; x < w - 8; ++x) {
            arrowPixels += image.pixel(x, y) != face ? 1 : 0;
        }
    }
    // The default style's drop-down box covers the right end of the face from top to bottom; here it is all one face.
    int dividerPixels = 0;
    for (int x = w - 14; x < w - 6; ++x) {
        dividerPixels += (image.pixel(x, 8) != face ? 1 : 0) + (image.pixel(x, image.height() - 9) != face ? 1 : 0);
    }
    if (arrowPixels < 8 || dividerPixels > 0) {
        std::fprintf(stderr, "%s: arrow pixels %d (need some), divider pixels %d (need none)\n", what, arrowPixels,
                     dividerPixels);
    }
    assert(arrowPixels >= 8 && dividerPixels == 0);
}

/// The chosen look reaches every painted widget: monochrome turns the whole palette grey, a finger accent colours
/// that finger's keys, and Color brings back the original hues. Settings is driven the way a learner would.
void testAppearanceSettingsReachTheWholeApp() {
    namespace theme = typing::ui::theme;
    const auto allGray = [](const QPalette &palette) {
        for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            for (int role = 0; role < QPalette::NColorRoles; ++role) {
                const QColor c = palette.color(group, static_cast<QPalette::ColorRole>(role));
                if (c.red() != c.green() || c.green() != c.blue()) {
                    return false;
                }
            }
        }
        return true;
    };
    auto service = std::make_shared<typing::application::ProgressService>(nullptr);
    typing::domain::ProfilePreferences preferences;  // a fresh profile: monochrome
    assert(preferences.colorScheme == "monochrome");
    (void)service->updatePreferences(preferences);
    MainWindow window(nullptr, service, 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);  // key presses only reach an active window
    QApplication::processEvents();
    assert(theme::activeScheme() == theme::ColorScheme::Monochrome);
    assert(allGray(window.palette()) && allGray(QApplication::palette()));
    assert(typing::ui::fingerColor(typing::application::Finger::Index).saturation() == 0);

    // A monochrome app has no colour on any page: the splash, home, practice, a lesson, the lesson list and settings.
    {
        MainWindow withSplash(nullptr, service, 800);
        withSplash.show();
        QTest::qWait(300);
        assert(colouredPixels(withSplash.grab().toImage()) == 0);
    }
    window.activateWindow();  // the splash window took the focus while it existed
    (void)QTest::qWaitForWindowActive(&window);
    assert(colouredPixels(window.grab().toImage()) == 0);  // home
    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    assert(window.findChild<typing::ui::PracticeView *>()->isVisible());
    assert(colouredPixels(window.grab().toImage()) == 0);  // practice, with its on-screen keyboard
    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_L);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    assert(window.findChild<typing::ui::TeachingView *>()->isCoursePageVisible());
    assert(colouredPixels(window.grab().toImage()) == 0);  // the lesson list
    QTest::keyClick(window.findChild<QListWidget *>(QStringLiteral("lessonList")), Qt::Key_Return);  // open the first lesson
    QApplication::processEvents();
    assert(window.findChild<typing::ui::TeachingView *>()->isLessonPageVisible());
    assert(colouredPixels(window.grab().toImage()) == 0);  // a lesson screen with the hands diagram
    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_Escape);

    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    assert(settings->isVisible());
    assert(colouredPixels(window.grab().toImage()) == 0);  // settings, including the finger swatches
    auto *schemeCombo = settings->findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"));
    auto *save = settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    assert(schemeCombo != nullptr && save != nullptr);

    settings->setFingerAccent(typing::application::Finger::Index, QColor("#ff8800"));
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("color")));
    save->click();
    assert(theme::activeScheme() == theme::ColorScheme::Color);
    assert(typing::ui::fingerColor(typing::application::Finger::Index) == QColor("#ff8800"));  // the chosen accent
    assert(typing::ui::fingerColor(typing::application::Finger::Middle) == QColor("#59A14F"));  // the scheme's colour
    assert(theme::fromPalette(window.palette()).target.saturation() > 0);
    // The page types itself out when it opens, and a machine running several checks at once takes its time over it, so
    // wait for the colour itself rather than for a set time. The page scrolls, so the finger swatches are brought into
    // view first, as a learner looking for them would.
    auto *pageScroll = settings->findChild<QScrollArea *>(QStringLiteral("pageScrollArea"));
    auto *firstSwatch = settings->findChild<QPushButton *>(QStringLiteral("fingerAccentButton0"));
    QElapsedTimer painting;
    painting.start();
    int coloured = 0;
    while (coloured == 0 && painting.elapsed() < 30000) {
        pageScroll->ensureWidgetVisible(firstSwatch);
        QApplication::processEvents();
        coloured = colouredPixels(window.grab().toImage());
        if (coloured == 0) {
            QTest::qWait(50);
        }
    }
    assert(coloured > 0);  // the finger swatches and accents are coloured now

    // And back: everything is grey again, accents included only when the learner kept them.
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("monochrome")));
    save->click();
    assert(theme::activeScheme() == theme::ColorScheme::Monochrome);
    assert(allGray(window.palette()) && allGray(QApplication::palette()));
    assert(typing::ui::fingerColor(typing::application::Finger::Middle).saturation() == 0);
    assert(typing::ui::fingerColor(typing::application::Finger::Index) == QColor("#ff8800"));  // still chosen

    // The appearance button flips the whole app between dark and light, in either scheme: at once, and Save keeps it.
    auto *appearance = settings->findChild<QPushButton *>(QStringLiteral("appearanceButton"));
    assert(appearance != nullptr);
    const auto isDark = [&window]() { return window.palette().color(QPalette::Window).lightness() < 128; };
    const bool startedDark = isDark();
    appearance->click();
    assert(isDark() == !startedDark);  // shown straight away, before it is saved
    save->click();
    assert(isDark() == !startedDark && (QApplication::palette().color(QPalette::Window).lightness() < 128) != startedDark);
    assert(allGray(window.palette()));
    appearance->click();
    save->click();
    assert(isDark() == startedDark);
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("color")));
    appearance->click();
    save->click();
    assert(isDark() == !startedDark);
    assert(theme::fromPalette(window.palette()).dark == !startedDark);
}

/// Theme, accent, corners and spacing reach the whole app as soon as they are picked in settings, before Save; leaving
/// without saving puts the saved look back everywhere, and a saved look is worn by a window started later.
void testLookPreviewReachesTheWholeApp() {
    namespace theme = typing::ui::theme;
    auto service = std::make_shared<typing::application::ProgressService>(nullptr);
    typing::domain::ProfilePreferences preferences;
    preferences.appearance = "light";  // a fixed appearance, so each theme's light palette is expected
    (void)service->updatePreferences(preferences);
    MainWindow window(nullptr, service, 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    assert(settings->isVisible());
    auto *themeCombo = settings->findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"));
    auto *corners = settings->findChild<QComboBox *>(QStringLiteral("cornerStyleCombo"));
    auto *density = settings->findChild<QComboBox *>(QStringLiteral("densityCombo"));
    auto *save = settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    auto *stack = window.findChild<QStackedWidget *>();
    auto *practiceCard = window.findChild<QWidget *>(QStringLiteral("homePracticeCard"));
    QLayout *column = settings->findChild<QWidget *>(QStringLiteral("contentColumn"))->layout();
    assert(themeCombo && corners && density && save && stack && practiceCard && column);
    assert(column->spacing() == theme::metrics::spacing);

    // The theme: the palette, the typing colours and the finger colours change before anything is saved.
    themeCombo->setCurrentIndex(themeCombo->findData(QStringLiteral("ocean")));
    assert(theme::activeScheme() == theme::ColorScheme::Ocean);
    assert(window.palette().color(QPalette::Window) == QColor("#EDF3F8"));
    assert(QApplication::palette().color(QPalette::Highlight) == QColor("#1D65A6"));
    assert(theme::fromPalette(window.palette()).target == QColor("#1D65A6"));
    assert(typing::ui::fingerColor(typing::application::Finger::Index) == QColor("#C9890D"));
    assert(service->profile().preferences().colorScheme == "monochrome");  // not saved

    // The accent replaces the theme's in the palette and on the next key, with text that reads on it.
    settings->setAccentColor(QColor("#FFD000"));
    assert(window.palette().color(QPalette::Highlight) == QColor("#FFD000"));
    assert(window.palette().color(QPalette::HighlightedText) == QColor(Qt::black));
    const auto tokens = theme::fromPalette(window.palette());
    assert(tokens.target == QColor("#FFD000") && tokens.onTarget == QColor(Qt::black));

    // Square corners and compact spacing reach style sheets set long before, and every layout.
    corners->setCurrentIndex(corners->findData(QStringLiteral("square")));
    assert(stack->styleSheet().contains(QStringLiteral("border-radius: 0px")));
    assert(!stack->styleSheet().contains(QStringLiteral("border-radius: 10px")));
    assert(practiceCard->styleSheet().contains(QStringLiteral("border-radius: 0px")));
    density->setCurrentIndex(density->findData(QStringLiteral("compact")));
    assert(column->spacing() == theme::spaced(theme::metrics::spacing));
    assert(column->spacing() < theme::metrics::spacing);

    // Leaving without saving puts the saved look back everywhere.
    QTimer::singleShot(0, []() {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box != nullptr);
        box->button(QMessageBox::Discard)->click();
    });
    QTest::keyClick(&window, Qt::Key_Escape);
    assert(!settings->isVisible());
    assert(theme::activeScheme() == theme::ColorScheme::Monochrome);
    assert(window.palette().color(QPalette::Window) == QColor("#F4F4F4"));
    assert(!theme::customAccent().isValid());
    assert(theme::activeCorners() == theme::Corners::Rounded);
    assert(stack->styleSheet().contains(QStringLiteral("border-radius: 10px")));
    assert(practiceCard->styleSheet().contains(QStringLiteral("border-radius: 14px")));
    assert(column->spacing() == theme::metrics::spacing);

    // Saved, the look stays once settings close, and a window started later wears it from the start.
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    themeCombo->setCurrentIndex(themeCombo->findData(QStringLiteral("ocean")));
    settings->setAccentColor(QColor("#FFD000"));
    corners->setCurrentIndex(corners->findData(QStringLiteral("square")));
    density->setCurrentIndex(density->findData(QStringLiteral("compact")));
    save->click();
    QTest::keyClick(&window, Qt::Key_Escape);
    assert(!settings->isVisible());
    assert(theme::activeScheme() == theme::ColorScheme::Ocean && theme::activeCorners() == theme::Corners::Square);
    assert(window.palette().color(QPalette::Highlight) == QColor("#FFD000"));
    MainWindow later(nullptr, service, 0);
    assert(later.palette().color(QPalette::Window) == QColor("#EDF3F8"));
    assert(later.palette().color(QPalette::Highlight) == QColor("#FFD000"));
    QLayout *laterColumn = later.findChild<typing::ui::SettingsView *>()->findChild<QWidget *>(QStringLiteral("contentColumn"))->layout();
    assert(laterColumn->spacing() == theme::spaced(theme::metrics::spacing));
}

/// The font chosen in settings reaches every label, a window started with it uses it, and "System default" undoes it.
void testFontChoiceReachesWholeApp() {
    typing::domain::ProfilePreferences preferences;
    const QString family = QStringLiteral("DejaVu Sans");
    if (!QFontDatabase::families().contains(family)) {
        qWarning("DejaVu Sans is not installed: skipping the font checks");
        return;
    }
    const QString original = QApplication::font().family();
    if (original == family) {
        qWarning("the default font is already DejaVu Sans: skipping the font checks");
        return;
    }
    auto service = std::make_shared<typing::application::ProgressService>(nullptr);
    preferences.fontFamily = family.toStdString();
    (void)service->updatePreferences(preferences);
    MainWindow window(nullptr, service, 0);  // a window started with a saved font uses it
    window.show();
    QApplication::processEvents();
    const auto *title = window.findChild<QLabel *>(QStringLiteral("homeTitleLabel"));
    assert(title != nullptr && title->font().family() == family);
    for (auto *button : window.findChildren<QPushButton *>()) {
        assert(button->font().family() == family);
    }
    assert(QApplication::font().family() == family);

    // Choosing "System default" in settings and saving puts every widget back on the original font.
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    auto *fontCombo = settings->findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"));
    assert(fontCombo->currentData().toString() == family);
    fontCombo->setCurrentIndex(0);
    settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"))->click();
    assert(title->font().family() == original);
    assert(QApplication::font().family() == original);
}

/// Saving a keyboard layout in settings reaches the keyboard and the lessons, with no restart.
void testKeyboardLayoutReachesTheKeyboardAndLessons() {
    using typing::application::KeyboardLayout;
    struct Guard {
        ~Guard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
    } guard;
    MainWindow window(nullptr, std::make_shared<typing::application::ProgressService>(nullptr), 0);
    window.show();
    QApplication::processEvents();
    auto *lessonList = window.findChild<QListWidget *>(QStringLiteral("lessonList"));
    assert(lessonList != nullptr && &KeyboardLayout::current() == &KeyboardLayout::usQwerty());
    assert(lessonList->item(12)->text().contains(QStringLiteral("W, X, and Semicolon")));

    window.findChild<QPushButton *>(QStringLiteral("homeSettingsButton"))->click();
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    auto *combo = settings->findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"));
    combo->setCurrentIndex(combo->findData(QStringLiteral("es")));
    settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"))->click();
    assert(KeyboardLayout::current().id() == "es");
    assert(lessonList->item(12)->text().contains(QStringLiteral("W, X, and Ñ")));  // the lessons follow at once

    combo->setCurrentIndex(combo->findData(QStringLiteral("us")));
    settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"))->click();
    assert(&KeyboardLayout::current() == &KeyboardLayout::usQwerty());
    assert(lessonList->item(12)->text().contains(QStringLiteral("W, X, and Semicolon")));
}

/// Picks a layout from the quick settings menu above the keyboard of `view`.
void pickFromQuickSettings(QWidget *view, const char *layoutId) {
    for (QAction *entry : view->findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"))->actions()) {
        if (entry->data().toString() == QLatin1String(layoutId)) {
            entry->trigger();
            return;
        }
    }
    assert(false && "layout not in the quick settings menu");
}

/// The quick settings above the keyboard change the layout where the learner is, with no trip to the settings page.
void testQuickSettingsChangeTheLayoutWithoutLeavingThePage() {
    using typing::application::KeyboardLayout;
    struct Guard {
        ~Guard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
    } guard;
    auto service = std::make_shared<typing::application::ProgressService>(nullptr);
    MainWindow window(nullptr, service, 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    auto *practice = window.findChild<typing::ui::PracticeView *>();
    auto *teaching = window.findChild<typing::ui::TeachingView *>();
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    auto *lessonList = window.findChild<QListWidget *>(QStringLiteral("lessonList"));

    // In Practice: the keyboard, its label and the saved setting change; the learner stays on the page.
    window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->click();
    pickFromQuickSettings(practice, "es");
    assert(practice->isVisible() && !settings->isVisible());
    assert(KeyboardLayout::current().id() == "es" && service->profile().preferences().keyboardLayout == "es");
    assert(practice->findChild<QLabel *>(QStringLiteral("keyboardLayoutName"))->text().contains(QStringLiteral("Español")));
    assert(teaching->findChild<QLabel *>(QStringLiteral("keyboardLayoutName"))->text().contains(QStringLiteral("Español")));
    assert(lessonList->item(12)->text().contains(QStringLiteral("W, X, and Ñ")));  // the lessons follow too

    // The settings page shows the new choice, and leaving it does not ask to save anything.
    QTest::keyClick(&window, Qt::Key_Escape);
    window.findChild<QPushButton *>(QStringLiteral("homeSettingsButton"))->click();
    assert(settings->findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"))->currentData().toString() == QStringLiteral("es"));
    QTimer::singleShot(200, []() { assert(QApplication::activeModalWidget() == nullptr); });  // a "Save your changes?" box would fail this
    settings->requestBack();
    QTest::qWait(300);

    // In a lesson: the learner stays in it, on the same screen. Nothing is asked and no other page opens.
    window.findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->click();
    QTest::keyClick(lessonList, Qt::Key_Return);
    assert(teaching->isLessonPageVisible());
    QTimer::singleShot(150, []() { assert(QApplication::activeModalWidget() == nullptr); });
    pickFromQuickSettings(teaching, "uk");
    QTest::qWait(250);
    assert(KeyboardLayout::current().id() == "uk" && teaching->isVisible() && teaching->isLessonPageVisible());
    assert(teaching->runner().currentLesson() != nullptr && teaching->runner().currentScreenIndex() == 0);
    assert(lessonList->item(12)->text().contains(QStringLiteral("W, X, and Semicolon")));
    assert(service->profile().preferences().keyboardLayout == "uk");

    // The lesson on screen takes the new glyphs at once. (A layout that is not offered yet, set the way the settings
    // page sets it, shows the change on the first screen: Dvorak has H and U where US has J and F.)
    typing::domain::ProfilePreferences preferences = service->profile().preferences();
    preferences.keyboardLayout = "dvorak";
    assert(service->updatePreferences(preferences).ok);
    settings->settingsSaved();
    assert(teaching->isLessonPageVisible() && teaching->runner().currentScreenIndex() == 0);
    assert(teaching->screenInstructionText().contains(QStringLiteral("H, U, and Space")));
    preferences.keyboardLayout = "us";
    assert(service->updatePreferences(preferences).ok);
    settings->settingsSaved();
    assert(teaching->isLessonPageVisible() && teaching->screenInstructionText().contains(QStringLiteral("J, F, and Space")));
}

/// The keyboard settings link opens settings from Practice and from a lesson, and Back returns to where it was opened.
void testKeyboardSettingsLinkReturnsToWhereItWasOpened() {
    using typing::application::KeyboardLayout;
    struct Guard {
        ~Guard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
    } guard;
    MainWindow window(nullptr, std::make_shared<typing::application::ProgressService>(nullptr), 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    auto *practice = window.findChild<typing::ui::PracticeView *>();
    auto *teaching = window.findChild<typing::ui::TeachingView *>();
    auto *settings = window.findChild<typing::ui::SettingsView *>();

    // From Practice. (Pausing a passage with keystrokes in it is covered by PracticeViewTest.)
    window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->click();
    assert(practice->isVisible());
    practice->findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    assert(settings->isVisible() && !practice->isVisible() && practice->typingWidget()->isPaused());
    QTest::keyClick(&window, Qt::Key_Escape);  // Back
    assert(practice->isVisible() && !settings->isVisible() && !practice->typingWidget()->isPaused());
    QTest::keyClick(&window, Qt::Key_Escape);
    assert(window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->isVisible());  // Practice's own Back still goes home

    // From a lesson: Back returns to the lesson.
    window.findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->click();
    QTest::keyClick(window.findChild<QListWidget *>(QStringLiteral("lessonList")), Qt::Key_Return);
    assert(teaching->isLessonPageVisible());
    teaching->findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    assert(settings->isVisible());
    QTest::keyClick(&window, Qt::Key_Escape);
    assert(teaching->isVisible() && teaching->isLessonPageVisible());

    // Changing the layout on the settings page: Back returns to the same lesson, already showing the new layout.
    teaching->findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    auto *combo = settings->findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"));
    combo->setCurrentIndex(combo->findData(QStringLiteral("es")));
    settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"))->click();
    QTest::keyClick(&window, Qt::Key_Escape);
    assert(teaching->isVisible() && teaching->isLessonPageVisible() && teaching->runner().currentLesson() != nullptr);
    assert(practice->findChild<QLabel *>(QStringLiteral("keyboardLayoutName"))->text().contains(QStringLiteral("Español")));
    assert(teaching->findChild<QLabel *>(QStringLiteral("keyboardLayoutName"))->text().contains(QStringLiteral("Español")));
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window(nullptr, std::make_shared<typing::application::ProgressService>(nullptr), 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    QApplication::processEvents();

    auto *practiceButton = window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"));
    auto *teachingButton = window.findChild<QPushButton *>(QStringLiteral("homeTeachingButton"));
    auto *settingsButton = window.findChild<QPushButton *>(QStringLiteral("homeSettingsButton"));
    assert(practiceButton != nullptr && teachingButton != nullptr && settingsButton != nullptr);
    assertButtonsConsistent(window, "home");

    // Scroll bars are slim everywhere (the page scroll areas and the lesson list), not the default wide ones.
    for (auto *scrollBar : window.findChildren<QScrollBar *>()) {
        scrollBar->ensurePolished();  // a hidden drop-down list is styled only once it is polished
        // 8px handle plus a 2px margin each side; the default style is wider.
        assert(scrollBar->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, scrollBar) == 12);
    }
    assert(!window.findChildren<QScrollBar *>().isEmpty());

    // The home footer promises arrow-key movement: Right/Down go to the next choice, Left/Up to the previous one.
    practiceButton->setFocus();
    QTest::keyClick(practiceButton, Qt::Key_Right);
    assert(teachingButton->hasFocus());
    QTest::keyClick(teachingButton, Qt::Key_Down);
    assert(settingsButton->hasFocus());
    QTest::keyClick(settingsButton, Qt::Key_Left);
    assert(teachingButton->hasFocus());
    QTest::keyClick(teachingButton, Qt::Key_Up);
    assert(practiceButton->hasFocus());

    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    auto *practice = window.findChild<typing::ui::PracticeView *>();
    assert(practice != nullptr && practice->isVisible());
    assertButtonsConsistent(window, "practice");

    auto *retryButton = practice->findChild<QPushButton *>(QStringLiteral("summaryRetryButton"));
    assert(retryButton != nullptr && retryButton->focusPolicy() != Qt::NoFocus);
    auto *typingWidget = practice->typingWidget();
    const QString prompt = QString::fromStdString(typingWidget->attempt()->promptUtf8());
    for (QChar character : prompt) {
        QKeyEvent event(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, QString(character));
        QApplication::sendEvent(typingWidget, &event);
    }
    assert(practice->isSummaryVisible());
    assert(retryButton->hasFocus());  // a finished passage hands the focus to the summary

    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_L);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    auto *teaching = window.findChild<typing::ui::TeachingView *>();
    assert(teaching != nullptr && teaching->isVisible());
    auto *lessonList = teaching->findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *lessonStart = teaching->findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    assert(lessonList != nullptr && lessonStart != nullptr && lessonList->hasFocus());
    assertButtonsConsistent(window, "lessons");
    QTest::keyClick(lessonList, Qt::Key_Tab);
    assert(lessonStart->hasFocus());
    QTest::keyClick(lessonStart, Qt::Key_Space);
    assert(teaching->isLessonPageVisible());
    auto *continueButton = teaching->findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    // Every lesson opens on a welcome screen: Continue is ready and holds the focus.
    assert(continueButton != nullptr && continueButton->isEnabled());
    assertButtonsConsistent(window, "lesson");
    assert(continueButton->hasFocus());

    QTest::keyClick(&window, Qt::Key_Escape);
    assert(teaching->isCoursePageVisible());
    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    assert(settings != nullptr && settings->isVisible());
    assertButtonsConsistent(window, "settings");

    auto *scale = settings->findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    auto *save = settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    auto *settingsBack = settings->findChild<QPushButton *>(QStringLiteral("settingsBackButton"));
    // The menu arrow is a drawn image the stylesheet points at (one for the resting face, one for the focused face).
    {
        const QString sheet = window.findChild<QStackedWidget *>()->styleSheet();
        const QRegularExpression arrow(QStringLiteral("down-arrow(?::focus)?\\s*\\{\\s*image:\\s*url\\(([^)]+)\\)"));
        auto matches = arrow.globalMatch(sheet);
        int found = 0;
        while (matches.hasNext()) {
            assert(QFile::exists(matches.next().captured(1)));
            ++found;
        }
        assert(found == 2);
    }
    assertMenuLooksLikeAButton(scale, "settings: text size menu");
    assertMenuLooksLikeAButton(settings->findChild<QComboBox *>(QStringLiteral("colorSchemeCombo")), "settings: color scheme menu");
    scale->setFocus();
    assertMenuLooksLikeAButton(scale, "settings: focused menu");  // the arrow stays visible on the highlighted face
    settingsBack->setFocus();
    auto *visual = settings->findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *sound = settings->findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    assert(scale != nullptr && save != nullptr && settingsBack != nullptr);
    assert(visual != nullptr && sound != nullptr && settingsBack->hasFocus());
    // The users come first (Switch is skipped while the active user is selected), then the settings.
    QTest::keyClick(settingsBack, Qt::Key_Tab);
    assert(settings->findChild<QListWidget *>(QStringLiteral("userList"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QLineEdit *>(QStringLiteral("newUserEdit"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("addUserButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(scale->hasFocus());
    scale->setCurrentIndex(scale->findData(20));
    QTest::keyClick(scale, Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("addFontButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("appearanceButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("accentColorButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("resetAccentColorButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("cornerStyleCombo"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("densityCombo"))->hasFocus());
    for (int i = 0; i < 5; ++i) {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        assert(settings->findChild<QPushButton *>(QStringLiteral("fingerAccentButton%1").arg(i))->hasFocus());
    }
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("resetAccentsButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(visual->hasFocus());
    QTest::keyClick(visual, Qt::Key_Tab);
    QTest::keyClick(sound, Qt::Key_Tab);
    assert(settings->findChild<QCheckBox *>(QStringLiteral("unlockAllLessonsCheck"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(save->hasFocus());
    QTest::keyClick(save, Qt::Key_Space);

    const auto titleFontSize = window.findChild<QLabel *>(QStringLiteral("homeTitleLabel"))->font().pointSizeF();
    assert(titleFontSize >= 32.0);

    testFontChoiceReachesWholeApp();
    testAppearanceSettingsReachTheWholeApp();
    testKeyboardLayoutReachesTheKeyboardAndLessons();
    testKeyboardSettingsLinkReturnsToWhereItWasOpened();
    testQuickSettingsChangeTheLayoutWithoutLeavingThePage();
    testLookPreviewReachesTheWholeApp();
}
