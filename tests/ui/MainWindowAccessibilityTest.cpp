#include "application/ProgressService.h"
#include "ui/MainWindow.h"
#include "ui/LiveTypingWidget.h"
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
#include <QTest>
#include <QToolButton>

#include <algorithm>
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
    assert(visual->hasFocus());
    QTest::keyClick(visual, Qt::Key_Tab);
    QTest::keyClick(sound, Qt::Key_Tab);
    assert(save->hasFocus());
    QTest::keyClick(save, Qt::Key_Space);

    const auto titleFontSize = window.findChild<QLabel *>(QStringLiteral("homeTitleLabel"))->font().pointSizeF();
    assert(titleFontSize >= 32.0);

    testFontChoiceReachesWholeApp();
}
