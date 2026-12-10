#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonProgressRepository.h"
#include "application/ProgressService.h"
#include "ui/LiveTypingWidget.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QKeyEvent>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>

#include <cassert>
#include <memory>
#include <string>

using typing::infrastructure::JsonLessonContentRepository;
using typing::infrastructure::JsonProgressRepository;
using typing::ui::LiveTypingWidget;
using typing::ui::TeachingView;

namespace {

void sendCharacter(LiveTypingWidget *target, QChar character) {
    const int key = character == QLatin1Char(' ') ? Qt::Key_Space : Qt::Key_unknown;
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, QString(character));
    QApplication::sendEvent(target, &event);
}

void typePrompt(LiveTypingWidget *target) {
    assert(target->attempt().has_value());
    const QString prompt = QString::fromStdString(target->attempt()->promptUtf8());
    for (QChar character : prompt) {
        sendCharacter(target, character);
    }
}

void testFirstLessonPauseRetryFinishAndReturn() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);
    QTemporaryDir profileDirectory;
    assert(profileDirectory.isValid());
    const std::string progressPath = profileDirectory.filePath(QStringLiteral("progress.json")).toStdString();
    auto progressService = std::make_shared<typing::application::ProgressService>(
        std::make_shared<JsonProgressRepository>(progressPath));
    TeachingView view(repository, progressService);
    view.show();

    auto *lessonList = view.findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *startButton = view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *pauseButton = view.findChild<QPushButton *>(QStringLiteral("lessonPauseButton"));
    auto *restartButton = view.findChild<QPushButton *>(QStringLiteral("lessonRestartButton"));
    auto *returnButton = view.findChild<QPushButton *>(QStringLiteral("returnToLessonsButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));

    assert(lessonList != nullptr && lessonList->count() == 6);
    assert(startButton != nullptr && startButton->isEnabled());
    assert(continueButton != nullptr);
    assert(pauseButton != nullptr);
    assert(restartButton != nullptr);
    assert(returnButton != nullptr);
    assert(typingWidget != nullptr);

    startButton->click();
    assert(view.isLessonPageVisible());
    assert(view.screenInstructionText().contains(QStringLiteral("Find J")));
    assert(view.fingerGuidanceText().contains(QStringLiteral("right index")));
    assert(typingWidget->attempt().has_value());
    assert(typingWidget->attempt()->promptUtf8() == "j jjjjjjjj");

    sendCharacter(typingWidget, QLatin1Char('j'));
    pauseButton->click();
    assert(typingWidget->isPaused());
    assert(typingWidget->attempt()->state() == typing::domain::AttemptState::Paused);
    pauseButton->click();
    assert(!typingWidget->isPaused());

    restartButton->click();
    assert(typingWidget->attempt()->typedLength() == 0);
    assert(!typingWidget->attempt()->isComplete());

    while (!view.isCompletionPageVisible()) {
        const auto *screen = view.runner().currentScreen();
        assert(screen != nullptr);
        if (screen->kind == typing::domain::LessonScreenKind::Instruction) {
            continueButton->click();
            continue;
        }
        typePrompt(typingWidget);
        assert(typingWidget->attempt()->isComplete());
        assert(continueButton->isEnabled());
        continueButton->click();
    }

    returnButton->click();
    assert(view.isCoursePageVisible());
    assert(typingWidget->attempt() == std::nullopt);
    const auto *completed = progressService->profile().lessonProgressFor("home-fj-space");
    assert(completed != nullptr && completed->completed && completed->attempts == 1);

    lessonList->setCurrentRow(1);
    assert(startButton->isEnabled());
    lessonList->setCurrentRow(4);
    assert(!startButton->isEnabled());
    lessonList->setCurrentRow(5);
    assert(!startButton->isEnabled());

    auto reloadedProgress = std::make_shared<typing::application::ProgressService>(
        std::make_shared<JsonProgressRepository>(progressPath));
    TeachingView reloadedView(repository, reloadedProgress);
    auto *reloadedList = reloadedView.findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *reloadedStart = reloadedView.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    assert(reloadedList != nullptr && reloadedList->count() == 6 && reloadedStart != nullptr);
    reloadedList->setCurrentRow(0);
    assert(reloadedStart->isEnabled());
    reloadedList->setCurrentRow(1);
    assert(reloadedStart->isEnabled());
    reloadedList->setCurrentRow(4);
    assert(!reloadedStart->isEnabled());
    reloadedList->setCurrentRow(5);
    assert(!reloadedStart->isEnabled());
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testFirstLessonPauseRetryFinishAndReturn();
    return 0;
}
