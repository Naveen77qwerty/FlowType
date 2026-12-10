#include "application/ProgressService.h"
#include "ui/MainWindow.h"
#include "ui/LiveTypingWidget.h"
#include "ui/PracticeView.h"
#include "ui/SettingsView.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QKeyEvent>
#include <QListWidget>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QTest>

#include <cassert>
#include <memory>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window(nullptr, std::make_shared<typing::application::ProgressService>(nullptr));
    window.show();
    QApplication::processEvents();

    auto *practiceButton = window.findChild<QPushButton *>(QStringLiteral("homePracticeButton"));
    auto *teachingButton = window.findChild<QPushButton *>(QStringLiteral("homeTeachingButton"));
    auto *settingsButton = window.findChild<QPushButton *>(QStringLiteral("homeSettingsButton"));
    assert(practiceButton != nullptr && teachingButton != nullptr && settingsButton != nullptr);

    QTest::keyClick(&window, Qt::Key_P, Qt::AltModifier);
    QApplication::processEvents();
    auto *practice = window.findChild<typing::ui::PracticeView *>();
    assert(practice != nullptr && practice->isVisible());

    auto *retryButton = practice->findChild<QPushButton *>(QStringLiteral("summaryRetryButton"));
    assert(retryButton != nullptr && retryButton->focusPolicy() != Qt::NoFocus);
    auto *typingWidget = practice->typingWidget();
    const QString prompt = QString::fromStdString(typingWidget->attempt()->promptUtf8());
    for (QChar character : prompt) {
        QKeyEvent event(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, QString(character));
        QApplication::sendEvent(typingWidget, &event);
    }
    assert(practice->isSummaryVisible());
    QTest::keyClick(typingWidget, Qt::Key_Tab);
    assert(retryButton->hasFocus());

    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_T, Qt::AltModifier);
    QApplication::processEvents();
    auto *teaching = window.findChild<typing::ui::TeachingView *>();
    assert(teaching != nullptr && teaching->isVisible());
    auto *lessonList = teaching->findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *lessonStart = teaching->findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    assert(lessonList != nullptr && lessonStart != nullptr && lessonList->hasFocus());
    QTest::keyClick(lessonList, Qt::Key_Tab);
    assert(lessonStart->hasFocus());
    QTest::keyClick(lessonStart, Qt::Key_Space);
    assert(teaching->isLessonPageVisible());
    auto *continueButton = teaching->findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    assert(continueButton != nullptr && continueButton->hasFocus());
    QTest::keyClick(continueButton, Qt::Key_Space);
    assert(teaching->typingWidget()->hasFocus());

    QTest::keyClick(&window, Qt::Key_Escape);
    assert(teaching->isCoursePageVisible());
    QTest::keyClick(&window, Qt::Key_Escape);
    QTest::keyClick(&window, Qt::Key_S, Qt::AltModifier);
    QApplication::processEvents();
    auto *settings = window.findChild<typing::ui::SettingsView *>();
    assert(settings != nullptr && settings->isVisible());

    auto *scale = settings->findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    auto *contrast = settings->findChild<QCheckBox *>(QStringLiteral("highContrastCheck"));
    auto *save = settings->findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    auto *settingsBack = settings->findChild<QPushButton *>(QStringLiteral("settingsBackButton"));
    auto *visual = settings->findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *sound = settings->findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    assert(scale != nullptr && contrast != nullptr && save != nullptr && settingsBack != nullptr);
    assert(visual != nullptr && sound != nullptr && settingsBack->hasFocus());
    QTest::keyClick(settingsBack, Qt::Key_Tab);
    assert(scale->hasFocus());
    scale->setCurrentIndex(scale->findData(150));
    QTest::keyClick(scale, Qt::Key_Tab);
    assert(contrast->hasFocus());
    contrast->setChecked(true);
    QTest::keyClick(contrast, Qt::Key_Tab);
    QTest::keyClick(visual, Qt::Key_Tab);
    QTest::keyClick(sound, Qt::Key_Tab);
    assert(save->hasFocus());
    QTest::keyClick(save, Qt::Key_Space);

    const auto titleFontSize = window.findChild<QLabel *>(QStringLiteral("homeTitleLabel"))->font().pointSizeF();
    assert(titleFontSize >= 32.0);
    assert(window.palette().color(QPalette::Window).lightness() < 20);
}
