#include "application/ProgressService.h"
#include "ui/MainWindow.h"
#include "ui/LiveTypingWidget.h"
#include "ui/FingerColors.h"
#include "ui/PracticeView.h"
#include "ui/SettingsView.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QCheckBox>
#include <QFontDatabase>
#include <QComboBox>
#include <QKeyEvent>
#include <QListWidget>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QTest>
#include <QToolButton>

#include <algorithm>
#include <QImage>
#include <cassert>
#include <cstdio>
#include <memory>

namespace {

/// One button look everywhere: every visible push button on a page is the same height, and there are no other kinds
/// of clickable button (a tool button would not carry the shared style).
void assertButtonsConsistent(MainWindow &window, const char *page) {
    QApplication::processEvents();
    int smallest = 100000;
    int tallest = 0;
    QString shortest;
    QString tallestText;
    for (auto *button : window.findChildren<QPushButton *>()) {
        if (!button->isVisible()) {
            continue;
        }
        if (button->height() < smallest) {
            smallest = button->height();
            shortest = button->text();
        }
        if (button->height() > tallest) {
            tallest = button->height();
            tallestText = button->text();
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
    QTest::qWait(1500);  // the page types itself out when it opens; look once it is complete
    assert(colouredPixels(window.grab().toImage()) > 0);  // the finger swatches and accents are coloured now

    // And back: everything is grey again, accents included only when the learner kept them.
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("monochrome")));
    save->click();
    assert(theme::activeScheme() == theme::ColorScheme::Monochrome);
    assert(allGray(window.palette()) && allGray(QApplication::palette()));
    assert(typing::ui::fingerColor(typing::application::Finger::Middle).saturation() == 0);
    assert(typing::ui::fingerColor(typing::application::Finger::Index) == QColor("#ff8800"));  // still chosen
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

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window(nullptr, std::make_shared<typing::application::ProgressService>(nullptr), 0);
    window.show();
    window.activateWindow();
    QTest::qWaitForWindowActive(&window);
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
    auto *visual = settings->findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *sound = settings->findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    assert(scale != nullptr && save != nullptr && settingsBack != nullptr);
    assert(visual != nullptr && sound != nullptr && settingsBack->hasFocus());
    QTest::keyClick(settingsBack, Qt::Key_Tab);
    assert(scale->hasFocus());
    scale->setCurrentIndex(scale->findData(150));
    QTest::keyClick(scale, Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QPushButton *>(QStringLiteral("addFontButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(settings->findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))->hasFocus());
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
    assert(save->hasFocus());
    QTest::keyClick(save, Qt::Key_Space);

    const auto titleFontSize = window.findChild<QLabel *>(QStringLiteral("homeTitleLabel"))->font().pointSizeF();
    assert(titleFontSize >= 32.0);

    testFontChoiceReachesWholeApp();
    testAppearanceSettingsReachTheWholeApp();
}
