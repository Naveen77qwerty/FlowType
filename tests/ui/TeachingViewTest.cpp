#include "infrastructure/JsonLessonContentRepository.h"
#include "ui/LiveTypingWidget.h"
#include "ui/TeachingView.h"

#include <QApplication>
#include <QKeyEvent>
#include <QListWidget>
#include <QPushButton>

#include <cassert>
#include <memory>
#include <string>

using typing::infrastructure::JsonLessonContentRepository;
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
    TeachingView view(repository);
    view.show();

    auto *lessonList = view.findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *startButton = view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *pauseButton = view.findChild<QPushButton *>(QStringLiteral("lessonPauseButton"));
    auto *restartButton = view.findChild<QPushButton *>(QStringLiteral("lessonRestartButton"));
    auto *returnButton = view.findChild<QPushButton *>(QStringLiteral("returnToLessonsButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));

    assert(lessonList != nullptr && lessonList->count() == 5);
    assert(startButton != nullptr && startButton->isEnabled());
    assert(continueButton != nullptr);
    assert(pauseButton != nullptr);
    assert(restartButton != nullptr);
    assert(returnButton != nullptr);
    assert(typingWidget != nullptr);

    startButton->click();
    assert(view.isLessonPageVisible());
    assert(view.screenInstructionText().contains(QStringLiteral("raised marks")));
    assert(view.fingerGuidanceText().contains(QStringLiteral("index finger")));

    continueButton->click();
    assert(typingWidget->attempt().has_value());
    assert(typingWidget->attempt()->promptUtf8() == "fff jjj fj jf f j");
    assert(!continueButton->isEnabled());

    sendCharacter(typingWidget, QLatin1Char('f'));
    pauseButton->click();
    assert(typingWidget->isPaused());
    assert(typingWidget->attempt()->state() == typing::domain::AttemptState::Paused);
    pauseButton->click();
    assert(!typingWidget->isPaused());

    restartButton->click();
    assert(typingWidget->attempt()->typedLength() == 0);
    assert(!typingWidget->attempt()->isComplete());

    typePrompt(typingWidget);
    assert(typingWidget->attempt()->isComplete());
    assert(continueButton->isEnabled());
    continueButton->click();
    assert(typingWidget->attempt()->promptUtf8() == "f j fj jf f  j");
    typePrompt(typingWidget);
    continueButton->click();

    assert(view.isCompletionPageVisible());
    returnButton->click();
    assert(view.isCoursePageVisible());
    assert(typingWidget->attempt() == std::nullopt);
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testFirstLessonPauseRetryFinishAndReturn();
    return 0;
}
