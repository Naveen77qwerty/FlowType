#include "application/ProgressService.h"
#include "ui/MainWindow.h"
#include "ui/PracticeView.h"
#include "ui/SettingsView.h"
#include "ui/SplashView.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QPushButton>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTest>

#include <cassert>
#include <memory>

using typing::ui::PracticeView;
using typing::ui::SettingsView;
using typing::ui::SplashView;
using typing::ui::TeachingView;

namespace {

std::shared_ptr<typing::application::ProgressService> service() {
    return std::make_shared<typing::application::ProgressService>(nullptr);
}

QPushButton *button(MainWindow &window, const char *name) {
    auto *found = window.findChild<QPushButton *>(QString::fromLatin1(name));
    assert(found != nullptr);
    return found;
}

bool onHome(MainWindow &window) {
    return !window.findChild<PracticeView *>()->isVisible() && !window.findChild<TeachingView *>()->isVisible() &&
           !window.findChild<SettingsView *>()->isVisible() && button(window, "homePracticeButton")->isVisible();
}

void testSplashShowsThenHome() {
    MainWindow window(nullptr, service(), 200);
    window.show();
    auto *splash = window.findChild<SplashView *>();
    assert(splash != nullptr && splash->isVisible());
    assert(!button(window, "homePracticeButton")->isVisible());

    // While the splash plays, the home keys do nothing.
    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    assert(splash->isVisible());
    assert(!window.findChild<PracticeView *>()->isVisible());

    QSignalSpy finished(splash, &SplashView::finished);
    assert(finished.wait(1000));
    QApplication::processEvents();
    assert(!splash->isVisible());
    assert(button(window, "homePracticeButton")->isVisible());
    assert(button(window, "homePracticeButton")->hasFocus());  // Practice starts highlighted
}

void testNoSplashWhenZero() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    assert(window.findChild<SplashView *>() == nullptr);
    assert(onHome(window));
}

void testSplashLogoSpellsFlowType() {
    const char32_t *letters = SplashView::logoLetters();
    const char32_t expected[] = U"flowtype";
    for (int i = 0; i < 8; ++i) {
        assert(letters[i] == expected[i]);
    }
}

// P, T and S only highlight; Enter opens the highlighted choice.
void testLettersHighlightAndEnterOpens() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    window.activateWindow();
    QApplication::processEvents();

    QTest::keyClick(&window, Qt::Key_L);
    assert(button(window, "homeTeachingButton")->hasFocus());
    assert(onHome(window));  // highlighted, not opened

    QTest::keyClick(&window, Qt::Key_S);
    assert(button(window, "homeSettingsButton")->hasFocus());
    QTest::keyClick(&window, Qt::Key_P);
    assert(button(window, "homePracticeButton")->hasFocus());
    assert(onHome(window));

    QTest::keyClick(&window, Qt::Key_L);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    assert(window.findChild<TeachingView *>()->isVisible());

    QTest::keyClick(&window, Qt::Key_Escape);
    QApplication::processEvents();
    assert(onHome(window));
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Enter);  // keypad Enter works too
    QApplication::processEvents();
    assert(window.findChild<SettingsView *>()->isVisible());
}

// Plain letters must never be swallowed once a section is open: they are the typing.
void testLettersAreNotShortcutsOutsideHome() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    QApplication::processEvents();
    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    auto *practice = window.findChild<PracticeView *>();
    assert(practice->isVisible());
    QTest::keyClick(&window, Qt::Key_S);  // would open Settings if still a shortcut
    QTest::keyClick(&window, Qt::Key_L);
    QApplication::processEvents();
    assert(practice->isVisible());
    assert(!window.findChild<SettingsView *>()->isVisible());
    assert(!window.findChild<TeachingView *>()->isVisible());
}

// Enter presses the focused button on every page, not only on home and default buttons.
void testEnterPressesFocusedButtonEverywhere() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    window.activateWindow();
    QApplication::processEvents();
    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    QPushButton *settingsBack = button(window, "settingsBackButton");
    assert(window.findChild<SettingsView *>()->isVisible() && settingsBack->hasFocus());
    QTest::keyClick(settingsBack, Qt::Key_Return);
    QApplication::processEvents();
    assert(onHome(window));

    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    QApplication::processEvents();
    QPushButton *practiceBack = button(window, "practiceBackButton");
    practiceBack->setFocus(Qt::TabFocusReason);
    QTest::keyClick(practiceBack, Qt::Key_Enter);
    QApplication::processEvents();
    assert(onHome(window));
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testSplashShowsThenHome();
    testNoSplashWhenZero();
    testSplashLogoSpellsFlowType();
    testLettersHighlightAndEnterOpens();
    testLettersAreNotShortcutsOutsideHome();
    testEnterPressesFocusedButtonEverywhere();
    return 0;
}
