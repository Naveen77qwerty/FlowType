#include "application/ProgressService.h"
#include "ui/LessonListDelegate.h"
#include "ui/MainWindow.h"
#include "ui/PracticeView.h"
#include "ui/SettingsView.h"
#include "ui/SplashView.h"
#include "ui/TeachingView.h"
#include "ui/TypewriterText.h"

#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QElapsedTimer>
#include <QFontInfo>
#include <QPushButton>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTest>

#include <cassert>
#include <memory>
#include <vector>

using typing::ui::PracticeView;
using typing::ui::SettingsView;
using typing::ui::SplashView;
using typing::ui::TeachingView;
using typing::ui::typewriter::TypewriterButton;
using typing::ui::typewriter::TypewriterLabel;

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
    // The Linux close button waits until the app has loaded.
    auto *closeButton = window.findChild<QPushButton *>(QStringLiteral("windowCloseButton"));
    assert(!closeButton || !closeButton->isVisible());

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
    assert(!closeButton || closeButton->isVisible());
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

/// The typing label with this object name (these classes carry no Q_OBJECT, so findChild cannot be used).
TypewriterLabel *typedLabel(MainWindow &window, const char *name) {
    for (auto *widget : window.findChildren<QWidget *>(QString::fromLatin1(name))) {
        if (auto *label = dynamic_cast<TypewriterLabel *>(widget)) {
            return label;
        }
    }
    return nullptr;
}

/// Everything on the home page that types itself out (the splash name and the other sections have their own checks).
std::vector<typing::ui::typewriter::Typewritable *> typedItems(MainWindow &window) {
    std::vector<typing::ui::typewriter::Typewritable *> items;
    auto *homePanel = window.findChild<QWidget *>(QStringLiteral("homeFrame"));
    assert(homePanel != nullptr);
    for (auto *widget : homePanel->findChildren<QWidget *>()) {
        if (auto *item = dynamic_cast<typing::ui::typewriter::Typewritable *>(widget)) {
            items.push_back(item);
        }
    }
    return items;
}

bool everythingTyped(MainWindow &window) {
    for (auto *item : typedItems(window)) {
        if (item->typedCount() != item->typedLength()) {
            return false;
        }
    }
    return true;
}

void waitUntilTyped(MainWindow &window) {
    QElapsedTimer clock;
    clock.start();
    while (!everythingTyped(window) && clock.elapsed() < 30000) {
        QTest::qWait(20);
    }
    assert(everythingTyped(window));
}

void testApplicationIsNamedFlowTypeUnderscore() {
    MainWindow window(nullptr, service(), 100);
    assert(window.windowTitle() == QStringLiteral("FlowType_"));
    assert(typedLabel(window, "homeTitleLabel")->fullText() == QStringLiteral("FlowType_"));
    assert(typedLabel(window, "splashTitle")->fullText() == QStringLiteral("FlowType_"));
}

void testSplashTypesTheNameWhileLoading() {
    MainWindow window(nullptr, service(), 600);
    window.show();
    auto *splash = window.findChild<SplashView *>();
    auto *name = typedLabel(window, "splashTitle");
    assert(splash != nullptr && name != nullptr);
    assert(name->typedCount() < name->typedLength());  // it has not appeared all at once
    QSignalSpy finished(splash, &SplashView::finished);
    QTest::qWait(300);
    assert(name->typedCount() > 0 || name->typedLength() == 0);  // typing is under way
    assert(finished.wait(2000));
    assert(name->typedCount() == name->typedLength());  // the whole name is there when loading ends
}

void testHomeTypesItselfOutInOrder() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    auto *title = typedLabel(window, "homeTitleLabel");
    auto *practice = button(window, "homePracticeButton");
    assert(title != nullptr && dynamic_cast<TypewriterButton *>(practice) != nullptr);
    assert(!everythingTyped(window));
    QTest::qWait(150);
    assert(title->typedCount() < title->typedLength());  // the name takes its time: it is still being typed
    // The name comes first; the cards only begin once the title and subtitle are done.
    assert(dynamic_cast<TypewriterButton *>(practice)->typedCount() == 0);
    waitUntilTyped(window);
    assert(title->typedCount() == title->typedLength());
}

void testSelectingACardTypesItAgain() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    waitUntilTyped(window);
    auto *practiceButton = dynamic_cast<TypewriterButton *>(button(window, "homePracticeButton"));
    auto *teachingButton = dynamic_cast<TypewriterButton *>(button(window, "homeTeachingButton"));
    assert(practiceButton != nullptr && teachingButton != nullptr);

    QTest::keyClick(&window, Qt::Key_L);  // selects Lessons
    assert(teachingButton->hasFocus());
    assert(teachingButton->typedCount() < teachingButton->typedLength());  // its card types itself out again
    assert(practiceButton->typedCount() == practiceButton->typedLength());  // the other card stays as it was
    waitUntilTyped(window);

    QTest::keyClick(&window, Qt::Key_P);
    assert(practiceButton->typedCount() < practiceButton->typedLength());
    waitUntilTyped(window);
}

/// The visible typing widgets inside one section.
std::vector<typing::ui::typewriter::Typewritable *> typedWithin(QWidget *section) {
    std::vector<typing::ui::typewriter::Typewritable *> items;
    for (auto *widget : section->findChildren<QWidget *>()) {
        if (auto *item = dynamic_cast<typing::ui::typewriter::Typewritable *>(widget); item != nullptr && widget->isVisible()) {
            items.push_back(item);
        }
    }
    return items;
}

bool sectionTyping(QWidget *section) {
    for (auto *item : typedWithin(section)) {
        if (item->typedCount() < item->typedLength()) {
            return true;
        }
    }
    return false;
}

void waitUntilSectionTyped(QWidget *section) {
    QElapsedTimer clock;
    clock.start();
    while (sectionTyping(section) && clock.elapsed() < 30000) {
        QTest::qWait(20);
    }
    assert(!sectionTyping(section));
}

void testEverySectionTypesItselfOutWhenItOpens() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    waitUntilTyped(window);

    // Practice, Lessons and Settings each start empty and type themselves out as they open.
    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *practice = window.findChild<PracticeView *>();
    assert(practice->isVisible() && !typedWithin(practice).empty() && sectionTyping(practice));
    waitUntilSectionTyped(practice);
    QTest::keyClick(&window, Qt::Key_Escape);

    QTest::keyClick(&window, Qt::Key_L);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *teaching = window.findChild<TeachingView *>();
    assert(teaching->isCoursePageVisible() && !typedWithin(teaching).empty() && sectionTyping(teaching));
    waitUntilSectionTyped(teaching);
    // Starting a lesson opens a new section too.
    QTest::keyClick(window.findChild<QListWidget *>(QStringLiteral("lessonList")), Qt::Key_Return);
    assert(teaching->isLessonPageVisible() && sectionTyping(teaching));
    waitUntilSectionTyped(teaching);
    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_Escape);

    QTest::keyClick(&window, Qt::Key_S);
    QTest::keyClick(&window, Qt::Key_Return);
    auto *settings = window.findChild<SettingsView *>();
    assert(settings->isVisible() && !typedWithin(settings).empty() && sectionTyping(settings));
    waitUntilSectionTyped(settings);
}

void testLeavingHomeMidTypingLeavesNothingHalfTyped() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    assert(!everythingTyped(window));  // still typing
    QTest::keyClick(&window, Qt::Key_P);
    QTest::keyClick(&window, Qt::Key_Return);  // opens Practice at once
    assert(window.findChild<PracticeView *>()->isVisible());
    assert(everythingTyped(window));  // nothing is left half typed behind the page
    QTest::keyClick(&window, Qt::Key_Escape);  // back home: it types itself out again
    assert(onHome(window));
    assert(!everythingTyped(window));
    waitUntilTyped(window);
}

/// A desktop without title bars (Hyprland, sway, i3) has no close button, so the window has keys for what a title bar
/// does. A Mac has Cmd+Q in its application menu instead, so these checks are for the other systems.
void testWindowHasKeysForQuitAndFullScreen() {
#ifndef Q_OS_MACOS
    {
        MainWindow window(nullptr, service(), 0);
        window.show();
        window.activateWindow();
        QApplication::processEvents();
        assert(window.isVisible());
        QTest::keyClick(&window, Qt::Key_Q, Qt::ControlModifier);
        assert(!window.isVisible());  // Ctrl+Q closes the window
    }
    {
        MainWindow window(nullptr, service(), 0);
        window.show();
        window.activateWindow();
        QApplication::processEvents();
        QTest::keyClick(&window, Qt::Key_F11);
        assert(window.isFullScreen());
        QTest::keyClick(&window, Qt::Key_F11);
        assert(!window.isFullScreen());  // F11 toggles full screen
        bool saysHowToQuit = false;
        for (const auto *label : window.findChildren<QLabel *>()) {
            saysHowToQuit = saysHowToQuit || label->text().contains(QStringLiteral("to quit"));
        }
        assert(saysHowToQuit);  // the home footer tells the learner how to quit without a title bar
    }
#endif
}

/// On Linux a close button (×) sits above every page, for desktops that draw no title bar. Windows and macOS have their
/// own title bar buttons, so the window adds none there.
// Ticking "Unlock every lesson" and saving opens the whole course straight away, without a restart.
void testUnlockingEveryLessonShowsAtOnce() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    QApplication::processEvents();
    auto *list = window.findChild<QListWidget *>(QStringLiteral("lessonList"));
    assert(list != nullptr && list->count() > 1);
    const auto lastState = [list]() {
        return list->item(list->count() - 1)->data(typing::ui::LessonListDelegate::StateRole).toInt();
    };
    assert(lastState() == typing::ui::LessonListDelegate::Locked);
    button(window, "homeSettingsButton")->click();
    window.findChild<QCheckBox *>(QStringLiteral("unlockAllLessonsCheck"))->setChecked(true);
    button(window, "saveSettingsButton")->click();
    assert(lastState() == typing::ui::LessonListDelegate::Ready);
}

void testWindowHasItsOwnCloseButtonOnLinux() {
    MainWindow window(nullptr, service(), 0);
    window.show();
    QApplication::processEvents();
    auto *closeButton = window.findChild<QPushButton *>(QStringLiteral("windowCloseButton"));
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    assert(!closeButton);
#else
    assert(closeButton && closeButton->isVisible());
    assert(!closeButton->accessibleName().isEmpty());
    // Still there on another page, and clicking it closes the window.
    auto *practiceButton = window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"));
    practiceButton->click();
    QApplication::processEvents();
    assert(closeButton->isVisible());
    closeButton->click();
    assert(!window.isVisible());
#endif
}

/// The home shows the major version ("v2") in its top-left corner.
void testHomeShowsTheVersionTopLeft() {
    MainWindow window(nullptr, service(), 0);
    window.resize(1280, 800);
    window.show();
    QApplication::processEvents();
    auto *version = window.findChild<QLabel *>(QStringLiteral("homeVersionLabel"));
    assert(version != nullptr && version->isVisible());
    assert(version->text() == QStringLiteral("v%1").arg(FLOWTYPE_VERSION_MAJOR));
    const QPoint corner = version->mapTo(&window, QPoint());
    const QWidget *title = window.findChild<QWidget *>(QStringLiteral("homeTitleLabel"));
    assert(corner.x() < window.width() / 4 && corner.y() < title->mapTo(&window, QPoint()).y());
}

/// Text size is chosen in pixels: body text is drawn at exactly that size, and Default keeps the system's.
void testTextSizeIsInPixels() {
    auto progress = service();
    typing::domain::ProfilePreferences preferences;
    preferences.textSizePx = 20;
    assert(progress->updatePreferences(preferences).ok);
    MainWindow window(nullptr, progress, 0);
    assert(QFontInfo(window.findChild<PracticeView *>()->font()).pixelSize() == 20);

    MainWindow plain(nullptr, service(), 0);
    assert(QFontInfo(plain.findChild<PracticeView *>()->font()).pixelSize() ==
           QFontInfo(QApplication::font()).pixelSize());
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testApplicationIsNamedFlowTypeUnderscore();
    testSplashTypesTheNameWhileLoading();
    testHomeTypesItselfOutInOrder();
    testSelectingACardTypesItAgain();
    testLeavingHomeMidTypingLeavesNothingHalfTyped();
    testEverySectionTypesItselfOutWhenItOpens();
    testSplashShowsThenHome();
    testNoSplashWhenZero();
    testSplashLogoSpellsFlowType();
    testLettersHighlightAndEnterOpens();
    testLettersAreNotShortcutsOutsideHome();
    testEnterPressesFocusedButtonEverywhere();
    testWindowHasKeysForQuitAndFullScreen();
    testWindowHasItsOwnCloseButtonOnLinux();
    testUnlockingEveryLessonShowsAtOnce();
    testHomeShowsTheVersionTopLeft();
    testTextSizeIsInPixels();
    return 0;
}
