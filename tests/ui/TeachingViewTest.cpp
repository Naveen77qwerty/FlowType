#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonProgressRepository.h"
#include "application/KeySet.h"
#include "application/ProgressService.h"
#include "ui/LiveTypingWidget.h"
#include "ui/LessonCards.h"
#include "ui/LessonListDelegate.h"
#include "ui/TypewriterText.h"
#include "ui/TeachingView.h"
#include "ui/TypingViews.h"

#include "application/KeyboardLayout.h"
#include "application/LessonRepository.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QAction>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <memory>
#include <string>

using typing::infrastructure::JsonLessonContentRepository;
using typing::infrastructure::JsonProgressRepository;
using typing::ui::LiveTypingWidget;
using typing::ui::TeachingView;

namespace {

void sendCharacter(QWidget *target, QChar character) {
    int key = Qt::Key_unknown;
    QString text(character);
    if (character == QLatin1Char(' ')) {
        key = Qt::Key_Space;
    } else if (character == QLatin1Char('\n')) {
        key = Qt::Key_Return;
        text = QStringLiteral("\r");
    } else if (character == QLatin1Char('\t')) {
        key = Qt::Key_Tab;
    }
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
    QApplication::sendEvent(target, &event);
}

/// Answers the next message box with `which` as soon as it opens.
void answerNextDialog(QMessageBox::StandardButton which) {
    QTimer::singleShot(0, [which]() {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box != nullptr);
        box->button(which)->click();
    });
}

/// Presses the key a key-finding screen asks for, as a learner would.
void pressKeyById(QWidget *panel, const std::string &keyId, bool correct = true) {
    char32_t ch = U'?';
    for (const auto &key : typing::application::KeyboardLayout::current().keys()) {
        if ((key.id == keyId) == correct) {
            ch = key.base;
            break;
        }
    }
    sendCharacter(panel, QChar(static_cast<char16_t>(ch)));
}

void typePrompt(LiveTypingWidget *target);

/// Plays whatever the current screen asks for, then presses Continue.
void completeScreen(TeachingView &view, QPushButton *continueButton) {
    using Kind = typing::domain::LessonScreenKind;
    const auto *screen = view.runner().currentScreen();
    assert(screen != nullptr);
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    switch (screen->kind) {
        case Kind::Instruction:
            if (!screen->targetKey.empty()) {
                assert(!continueButton->isEnabled());
                pressKeyById(view.findChild<QLabel *>(QStringLiteral("lessonInstructionPanel")), screen->targetKey);
            }
            break;
        case Kind::Typing:
        case Kind::TimedTest:
        case Kind::PersonalizedPractice:
            typePrompt(typingWidget);
            if (!typingWidget->attempt()->isComplete()) {
                fprintf(stderr, "screen %s not completed; typed %zu of %zu characters\n", screen->id.c_str(),
                         typingWidget->attempt()->typedLength(), typingWidget->attempt()->promptLength());
            }
            assert(typingWidget->attempt()->isComplete());
            break;
        case Kind::FreeResponse: {
            auto *edit = view.findChild<QPlainTextEdit *>(QStringLiteral("lessonFreeResponseEdit"));
            assert(!continueButton->isEnabled());
            edit->setPlainText(QStringLiteral("word ").repeated(screen->minimumWords));
            break;
        }
        case Kind::Reflection:
            break;
    }
    assert(continueButton->isEnabled());
    continueButton->click();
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

    assert(lessonList != nullptr && lessonList->count() == 28);
    assert(startButton != nullptr && startButton->isEnabled());
    assert(continueButton != nullptr);
    assert(pauseButton != nullptr);
    assert(restartButton != nullptr);
    assert(returnButton != nullptr);
    assert(typingWidget != nullptr);

    startButton->click();
    assert(view.isLessonPageVisible());
    assert(view.screenInstructionText().contains(QStringLiteral("Welcome")));
    assert(view.fingerGuidanceText().contains(QStringLiteral("index")));

    // Skip the welcome screen and the key-finding screen for J to reach the first drill.
    completeScreen(view, continueButton);
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::Instruction);
    assert(view.runner().currentScreen()->targetKey == "j");
    assert(!continueButton->isEnabled());
    pressKeyById(view.findChild<QLabel *>(QStringLiteral("lessonInstructionPanel")), "j", false);
    assert(!continueButton->isEnabled());
    completeScreen(view, continueButton);
    assert(typingWidget->attempt().has_value());
    assert(typingWidget->attempt()->promptUtf8() == "jjjjjjjj");

    sendCharacter(typingWidget, QLatin1Char('j'));
    pauseButton->click();
    assert(typingWidget->isPaused());
    assert(typingWidget->attempt()->state() == typing::domain::AttemptState::Paused);
    pauseButton->click();
    assert(!typingWidget->isPaused());

    pauseButton->click();
    restartButton->click();  // restarting a paused screen starts it unpaused
    assert(pauseButton->text() == QStringLiteral("Pause") && !typingWidget->isPaused());
    assert(typingWidget->attempt()->typedLength() == 0);
    assert(!typingWidget->attempt()->isComplete());

    // A failed screen shows its result; Restart must bring the passage back to type again.
    for (int i = 0; i < 8; ++i) {
        sendCharacter(typingWidget, QLatin1Char('k'));
    }
    auto *resultCard = view.findChild<typing::ui::ResultCard *>();
    assert(resultCard != nullptr && resultCard->isVisible() && !resultCard->passed());
    restartButton->click();
    assert(!resultCard->isVisible());
    assert(typingWidget->isVisible() && typingWidget->attempt()->typedLength() == 0);

    while (!view.isCompletionPageVisible()) {
        completeScreen(view, continueButton);
    }

    // Finishing lesson 1 unlocks lesson 2: the completion page offers it, and the list moves to it.
    auto *nextButton = view.findChild<QPushButton *>(QStringLiteral("nextLessonButton"));
    assert(nextButton != nullptr && nextButton->isVisible());
    auto *completionStars = view.findChild<typing::ui::StarsWidget *>(QStringLiteral("lessonCompletionStars"));
    assert(completionStars != nullptr && completionStars->isVisible() && completionStars->stars() == 3);
    returnButton->click();
    assert(view.isCoursePageVisible());
    assert(lessonList->currentRow() == 1);
    assert(typingWidget->attempt() == std::nullopt);
    const auto *completed = progressService->profile().lessonProgressFor("lk1-01-j-f-space");
    assert(completed != nullptr && completed->completed && completed->attempts == 1);

    lessonList->setCurrentRow(1);
    assert(startButton->isEnabled());
    lessonList->setCurrentRow(4);   // review needs lessons 1-4
    assert(!startButton->isEnabled());
    lessonList->setCurrentRow(5);   // personalised practice follows the review
    assert(!startButton->isEnabled());
    lessonList->setCurrentRow(18);  // Course 2 starts after Course 1
    assert(!startButton->isEnabled());

    auto reloadedProgress = std::make_shared<typing::application::ProgressService>(
        std::make_shared<JsonProgressRepository>(progressPath));
    TeachingView reloadedView(repository, reloadedProgress);
    auto *reloadedList = reloadedView.findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *reloadedStart = reloadedView.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    assert(reloadedList != nullptr && reloadedList->count() == 28 && reloadedStart != nullptr);
    // Coming back later, the list offers where the learner left off (lesson 2), not the finished lesson 1.
    assert(reloadedList->currentRow() == 1);
    reloadedList->setCurrentRow(0);
    assert(reloadedStart->isEnabled());
    reloadedList->setCurrentRow(1);
    assert(reloadedStart->isEnabled());
    reloadedList->setCurrentRow(4);
    assert(!reloadedStart->isEnabled());
    reloadedList->setCurrentRow(5);
    assert(!reloadedStart->isEnabled());
}

class MemoryRepository final : public typing::application::LessonRepository {
public:
    explicit MemoryRepository(std::vector<typing::domain::Lesson> lessons) : lessons_(std::move(lessons)) {}
    [[nodiscard]] const std::vector<typing::domain::Lesson> &lessons() const noexcept override { return lessons_; }

private:
    std::vector<typing::domain::Lesson> lessons_;
};

const char *const kPersonalizedLesson = R"({
        "schemaVersion": 1,
        "lessons": [{
            "id": "mine", "title": "Mine", "order": 1, "kind": "focusedPractice",
            "targetKeys": ["f", "j", "k", "d", "e", "i", "n", "space"], "previouslyLearnedKeys": [],
            "instruction": "Overview.", "fingerGuidance": "Index fingers.",
            "screens": [
                {"id": "intro", "kind": "instruction", "instruction": "A one minute timed session."},
                {"id": "mine", "kind": "personalizedPractice", "instruction": "Practice.", "text": "fj jf dk", "timeLimitSeconds": 60}
            ],
            "completion": {"minimumAccuracyPercent": 80, "minimumTypingScreens": 0},
            "reviewOf": []
        }]
    })";

QString screenInstruction(TeachingView &view) {
    auto *label = dynamic_cast<typing::ui::typewriter::TypewriterLabel *>(
        view.findChild<QLabel *>(QStringLiteral("lessonScreenInstruction")));
    assert(label != nullptr);
    return label->fullText();
}

// Until FlowType has seen enough of a learner's typing, the personalized session is the lesson's built-in passage,
// timed, and it says so.
void testPersonalizedLessonUsesTheBuiltInPassageAtFirst() {
    auto repository = std::make_shared<MemoryRepository>(JsonLessonContentRepository::parseJson(kPersonalizedLesson));
    TeachingView view(repository);
    view.show();
    auto *startButton = view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    auto *timerLabel = view.findChild<QLabel *>(QStringLiteral("lessonTimerLabel"));
    startButton->click();

    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::Instruction);  // the intro
    completeScreen(view, continueButton);
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::PersonalizedPractice);
    assert(typingWidget->attempt()->promptUtf8() == "fj jf dk");
    assert(timerLabel->isVisible());
    assert(screenInstruction(view).contains(QStringLiteral("built-in")));
    completeScreen(view, continueButton);
    assert(view.isCompletionPageVisible());
}

// With enough evidence the passage is written for the learner: around their weak key, only in the lesson's keys, and
// the screen says what it works on. Every typed lesson screen teaches the model.
void testPersonalizedLessonIsWrittenAroundTheLearnersWeakness() {
    QTemporaryDir profileDirectory;
    assert(profileDirectory.isValid());
    auto progress = std::make_shared<typing::application::ProgressService>(std::make_shared<JsonProgressRepository>(
        profileDirectory.filePath(QStringLiteral("progress.json")).toStdString()));
    typing::domain::AttemptObservations seen;
    seen.keys = {{"f", 40, 1, 0, 0.0, 0}, {"j", 40, 1, 0, 0.0, 0}, {"d", 40, 1, 0, 0.0, 0}, {"e", 40, 1, 0, 0.0, 0},
                 {"i", 40, 1, 0, 0.0, 0}, {"n", 40, 1, 0, 0.0, 0}, {"k", 40, 12, 0, 0.0, 0}, {"space", 40, 0, 0, 0.0, 0}};
    for (int i = 0; i < 3; ++i) {
        assert(progress->recordObservations(seen).ok);
    }
    auto repository = std::make_shared<MemoryRepository>(JsonLessonContentRepository::parseJson(kPersonalizedLesson));
    TeachingView view(repository, progress);
    view.show();
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"))->click();
    completeScreen(view, continueButton);  // the intro

    const std::string passage = typingWidget->attempt()->promptUtf8();
    assert(passage != "fj jf dk");
    assert(passage.size() >= 100);
    assert(typing::application::KeySet::fromKeys({"f", "j", "k", "d", "e", "i", "n", "space"}).allowsText(passage));
    assert(std::count(passage.begin(), passage.end(), 'k') * 10 > static_cast<long>(passage.size()) / 2);
    assert(screenInstruction(view).contains(QStringLiteral("Focus on")));
    assert(screenInstruction(view).contains(QStringLiteral("k")));
    assert(!screenInstruction(view).contains(QStringLiteral("\n- ")));  // one sentence: the column is narrow

    const std::size_t sessions = progress->profile().skills().sessions();
    completeScreen(view, continueButton);
    assert(progress->profile().skills().sessions() == sessions + 1);
}

void testTimedFreeResponsePersonalizedAndKeyFoundScreens() {
    const auto lessons = JsonLessonContentRepository::parseJson(R"({
        "schemaVersion": 1,
        "lessons": [{
            "id": "mixed", "title": "Mixed", "order": 1, "kind": "focusedPractice",
            "targetKeys": ["f", "j"], "previouslyLearnedKeys": ["space", "enter", "tab"],
            "instruction": "Mixed screens.", "fingerGuidance": "Index fingers.",
            "screens": [
                {"id": "find-f", "kind": "instruction", "instruction": "Press F.", "targetKey": "f"},
                {"id": "find-enter", "kind": "instruction", "instruction": "Press Enter.", "targetKey": "enter"},
                {"id": "lines", "kind": "typing", "instruction": "Type two lines.", "text": "fj\nfj\n\tj"},
                {"id": "write", "kind": "freeResponse", "instruction": "Write three words.", "minimumWords": 3},
                {"id": "mine", "kind": "personalizedPractice", "instruction": "Practice.", "text": "fj jf", "timeLimitSeconds": 60},
                {"id": "timed", "kind": "timedTest", "instruction": "Go.", "text": "fjfjfjfjfjfjfjfj", "timeLimitSeconds": 1}
            ],
            "completion": {"minimumAccuracyPercent": 90, "minimumTypingScreens": 1},
            "reviewOf": []
        }]
    })");
    auto repository = std::make_shared<MemoryRepository>(lessons);
    TeachingView view(repository);
    view.show();
    auto *startButton = view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    auto *timerLabel = view.findChild<QLabel *>(QStringLiteral("lessonTimerLabel"));
    startButton->click();

    completeScreen(view, continueButton);   // find F
    completeScreen(view, continueButton);   // find Enter (Return key)
    assert(typingWidget->attempt()->promptUtf8() == "fj\nfj\n\tj");
    assert(!timerLabel->isVisible());
    completeScreen(view, continueButton);   // typed with Enter and Tab keys
    // Free response from the keyboard alone: Tab never types into the box, and Ctrl+Enter submits.
    auto *edit = view.findChild<QPlainTextEdit *>(QStringLiteral("lessonFreeResponseEdit"));
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::FreeResponse);
    for (QChar character : QStringLiteral("one two three")) {
        sendCharacter(edit, character);
    }
    QTest::keyClick(edit, Qt::Key_Tab);
    assert(!edit->toPlainText().contains(QLatin1Char('\t')));
    QTest::keyClick(edit, Qt::Key_Return, Qt::ControlModifier);
    assert(!edit->toPlainText().contains(QLatin1Char('\n')));
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::PersonalizedPractice);
    // Personalized practice is typed against the clock like a timed test.
    assert(timerLabel->isVisible());
    assert(typingWidget->attempt()->promptUtf8() == "fj jf");
    completeScreen(view, continueButton);

    // The timed test ends by itself when the time runs out, scoring what was typed.
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::TimedTest);
    sendCharacter(typingWidget, QLatin1Char('f'));
    sendCharacter(typingWidget, QLatin1Char('x'));  // a mistake does not block the screen
    assert(!typingWidget->attempt()->isComplete());
    assert(!continueButton->isEnabled());
    QElapsedTimer settling;
    settling.start();
    while (!typingWidget->attempt()->isComplete() && settling.elapsed() < 30000) {
        QTest::qWait(10);
    }
    assert(typingWidget->attempt()->isComplete());
    assert(continueButton->isEnabled());
    assert(timerLabel->text().contains(QStringLiteral("0:00")));
    continueButton->click();
    assert(view.isCompletionPageVisible());
}

// A find screen for a Shift character ("!") accepts only the shifted key, and says why the bare key is not enough.
void testShiftedTargetNeedsShift() {
    const auto lessons = JsonLessonContentRepository::parseJson(R"({
        "schemaVersion": 1,
        "lessons": [{
            "id": "bang", "title": "Bang", "order": 1, "kind": "focusedPractice",
            "targetKeys": ["1"], "previouslyLearnedKeys": [], "instruction": "Symbols.", "fingerGuidance": "Pinky.",
            "screens": [
                {"id": "find-bang", "kind": "instruction", "instruction": "Hold Shift and press 1 to type !.",
                 "targetKey": "1", "targetShifted": true}
            ],
            "completion": {"minimumAccuracyPercent": 0, "minimumTypingScreens": 0},
            "reviewOf": []
        }]
    })");
    TeachingView view(std::make_shared<MemoryRepository>(lessons));
    view.show();
    view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"))->click();
    auto *panel = view.findChild<QLabel *>(QStringLiteral("lessonInstructionPanel"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *feedback = view.findChild<QLabel *>(QStringLiteral("lessonResultFeedback"));
    sendCharacter(panel, QLatin1Char('1'));
    assert(!continueButton->isEnabled());
    assert(feedback->text().contains(QStringLiteral("Shift")));
    sendCharacter(panel, QLatin1Char('!'));
    assert(continueButton->isEnabled());
}

// Each typing screen is drawn the way its lesson data says, and the list carries what the delegate paints.
void testScreensUsePresentationFromLessonData() {
    using Kind = typing::domain::LessonScreenKind;
    using Presentation = typing::domain::TypingPresentation;
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);
    QTemporaryDir profileDirectory;
    auto progressService = std::make_shared<typing::application::ProgressService>(
        std::make_shared<JsonProgressRepository>(profileDirectory.filePath(QStringLiteral("progress.json")).toStdString()));
    TeachingView view(repository, progressService);
    view.show();

    // List rows: first lesson opens a chapter, is ready (not locked) and has no stars yet; later ones are locked.
    auto *lessonList = view.findChild<QListWidget *>(QStringLiteral("lessonList"));
    using Delegate = typing::ui::LessonListDelegate;
    assert(!lessonList->item(0)->data(Delegate::ChapterRole).toString().isEmpty());
    assert(lessonList->item(0)->data(Delegate::StateRole).toInt() == Delegate::Ready);
    assert(lessonList->item(1)->data(Delegate::ChapterRole).toString().isEmpty());
    assert(lessonList->item(1)->data(Delegate::StateRole).toInt() == Delegate::Locked);
    assert(lessonList->item(0)->data(Delegate::StarsRole).toInt() == 0);

    view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"))->click();
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    typingWidget->setAnimationsEnabled(false);
    auto *canvas = typingWidget->findChild<typing::ui::TypingCanvas *>(QStringLiteral("typingCanvas"));
    assert(canvas != nullptr);

    int checked = 0;
    bool sawNonText = false;
    while (view.runner().currentScreen() != nullptr && !view.isCompletionPageVisible() && checked < 40) {
        const auto *screen = view.runner().currentScreen();
        if (screen->kind == Kind::Typing) {
            assert(typingWidget->presentation() == screen->presentation);
            assert(canvas->isVisible() == (screen->presentation != Presentation::Text));
            sawNonText = sawNonText || screen->presentation != Presentation::Text;
        }
        completeScreen(view, continueButton);
        ++checked;
    }
    assert(sawNonText);
    assert(view.isCompletionPageVisible());
}

// The instruction of every lesson screen types itself out when the screen appears, and the full text is always there to read.
void testLessonInstructionsTypeThemselvesOut() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);
    QTemporaryDir profileDirectory;
    auto progressService = std::make_shared<typing::application::ProgressService>(
        std::make_shared<JsonProgressRepository>(profileDirectory.filePath(QStringLiteral("progress.json")).toStdString()));
    TeachingView view(repository, progressService);
    view.show();
    const auto waitUntilTyped = [](typing::ui::typewriter::Typewritable *item) {
        QElapsedTimer clock;
        clock.start();
        while (item->typedCount() < item->typedLength() && clock.elapsed() < 30000) {
            QTest::qWait(10);
        }
        assert(item->typedCount() == item->typedLength());
    };

    view.findChild<QPushButton *>(QStringLiteral("lessonStartButton"))->click();
    auto *panel = dynamic_cast<typing::ui::typewriter::Typewritable *>(
        view.findChild<QLabel *>(QStringLiteral("lessonInstructionPanel")));
    assert(panel != nullptr);
    assert(panel->typedCount() == 0);  // the welcome screen's instruction starts empty ...
    assert(view.screenInstructionText().contains(QStringLiteral("Welcome")));  // ... but is all there to read
    // ... and types itself out: sampled often, because a slow machine can run several of the animation's steps between
    // two samples, and one that is slow enough would see only the finished text.
    bool sawPartText = false;
    QElapsedTimer typing;
    typing.start();
    while (panel->typedCount() < panel->typedLength() && typing.elapsed() < 30000) {
        sawPartText = sawPartText || panel->typedCount() > 0;
        QTest::qWait(1);
    }
    if (!sawPartText) {
        std::fprintf(stderr, "the instruction went from empty to all %d characters without a step in between\n",
                     panel->typedLength());
    }
    assert(sawPartText);
    waitUntilTyped(panel);

    // The next screen's instruction types too.
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    continueButton->click();
    assert(panel->typedCount() == 0);
    waitUntilTyped(panel);
}

/// Pixels that are clearly green (the completed-lesson tick), in a picture of the list.
int greenPixels(const QImage &image) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            count += (c.green() > c.red() + 40 && c.green() > c.blue() + 20) ? 1 : 0;
        }
    }
    return count;
}

// The tick on a completed lesson is green, but only while its row is not selected (a selected row is drawn in the
// highlight colours, where a green tick would clash). The disc behind the tick is the same either way.
void testCompletedTickIsGreenUnlessSelected() {
    using Delegate = typing::ui::LessonListDelegate;
    QListWidget list;
    list.setItemDelegate(new Delegate(&list));
    auto *done = new QListWidgetItem(QStringLiteral("J, F, and Space"), &list);
    done->setData(Delegate::StateRole, Delegate::Complete);
    done->setData(Delegate::StarsRole, 2);
    done->setData(Delegate::OrderRole, 1);
    done->setData(Delegate::TitleRole, QStringLiteral("J, F, and Space"));
    done->setData(Delegate::DetailRole, QStringLiteral("Keys: J, F, Space"));
    auto *ready = new QListWidgetItem(QStringLiteral("U, R, and K"), &list);
    ready->setData(Delegate::StateRole, Delegate::Ready);
    ready->setData(Delegate::OrderRole, 2);
    ready->setData(Delegate::TitleRole, QStringLiteral("U, R, and K"));
    ready->setData(Delegate::DetailRole, QStringLiteral("Keys: U, R, K"));
    list.resize(640, 200);
    list.show();

    list.setCurrentRow(1);  // the completed row is not the selected one
    QApplication::processEvents();
    assert(greenPixels(list.grab().toImage()) > 20);

    list.setCurrentRow(0);  // selected: highlight colours only
    QApplication::processEvents();
    assert(greenPixels(list.grab().toImage()) == 0);
}

}  // namespace

/// Puts the US layout back whatever a test does, so a failing assert cannot leak a layout into the next test.
struct LayoutGuard {
    ~LayoutGuard() { typing::application::KeyboardLayout::setCurrent(typing::application::KeyboardLayout::usQwerty()); }
};

/// The lessons teach the same positions with the glyphs of the layout in use, and follow when it changes, right where
/// the learner is: same lesson, same screen, nothing to confirm and no other page.
void testLessonsFollowTheKeyboardLayout() {
    using typing::application::KeyboardLayout;
    LayoutGuard guard;
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);

    KeyboardLayout::setCurrent(KeyboardLayout::byId("dvorak"));
    TeachingView view(repository, std::make_shared<typing::application::ProgressService>(nullptr));
    view.show();
    auto *lessonList = view.findChild<QListWidget *>(QStringLiteral("lessonList"));
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    assert(lessonList->item(0)->text().contains(QStringLiteral("H, U, and Space")));  // J and F are H and U here
    assert(lessonList->item(0)->data(Qt::UserRole + 1).toString() == QStringLiteral("H, U, Space"));

    view.startSelectedLesson();
    completeScreen(view, continueButton);  // welcome
    assert(view.runner().currentScreen()->targetKey == "j");  // still the position
    assert(QString::fromStdString(view.runner().currentScreen()->instruction).contains(QStringLiteral("press the H key")));
    completeScreen(view, continueButton);  // press the H key
    assert(view.runner().currentScreenIndex() == 2);
    assert(typingWidget->attempt()->promptUtf8() == "hhhhhhhh");
    for (int i = 0; i < 3; ++i) {
        sendCharacter(typingWidget, QLatin1Char('h'));  // part-way through the first drill
    }
    assert(typingWidget->attempt()->typedLength() == 3);

    // Back on US, in the middle of that screen: the lesson stays, on the same screen, and the screen starts again
    // with the new text. Nothing asks, and no other page opens.
    KeyboardLayout::setCurrent(KeyboardLayout::usQwerty());
    view.refreshForLayout();
    assert(view.isLessonPageVisible() && !view.isCoursePageVisible());
    assert(view.runner().currentLesson() != nullptr && view.runner().currentLesson()->id == "lk1-01-j-f-space");
    assert(view.runner().currentScreenIndex() == 2);
    assert(typingWidget->attempt()->promptUtf8() == "jjjjjjjj" && typingWidget->attempt()->typedLength() == 0);
    assert(QString::fromStdString(view.runner().currentLesson()->title) == QStringLiteral("J, F, and Space"));
    assert(lessonList->item(0)->text().contains(QStringLiteral("J, F, and Space")));
    completeScreen(view, continueButton);  // the new drill plays through
    assert(view.runner().currentScreenIndex() == 3 && view.runner().currentScreen()->targetKey == "f");
    assert(QString::fromStdString(view.runner().currentScreen()->instruction).contains(QStringLiteral("press the F key")));

    // A finished lesson has nothing to keep: its page gives way to the course list.
    KeyboardLayout::setCurrent(KeyboardLayout::byId("dvorak"));
    view.refreshForLayout();
    assert(view.isLessonPageVisible());
    assert(QString::fromStdString(view.runner().currentScreen()->instruction).contains(QStringLiteral("press the U key")));
    view.returnToCourseList();
    view.refreshForLayout();
    assert(view.isCoursePageVisible() && view.runner().currentLesson() == nullptr);
}

/// The keyboard settings link pauses the lesson being typed and asks for settings; the lesson waits at Resume.
void testKeyboardSettingsLinkPausesTheLesson() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);
    TeachingView view(repository, std::make_shared<typing::application::ProgressService>(nullptr));
    view.show();
    view.activateWindow();
    (void)QTest::qWaitForWindowActive(&view);
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *pauseButton = view.findChild<QPushButton *>(QStringLiteral("lessonPauseButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    auto *allSettings = view.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"));
    assert(allSettings != nullptr);
    QSignalSpy asked(&view, &TeachingView::settingsRequested);

    view.startSelectedLesson();
    completeScreen(view, continueButton);  // welcome
    completeScreen(view, continueButton);  // find the J key
    assert(view.runner().currentScreen()->kind == typing::domain::LessonScreenKind::Typing);
    sendCharacter(typingWidget, QLatin1Char('j'));
    allSettings->trigger();  // "All settings..." in the keyboard's quick settings
    assert(asked.count() == 1);
    assert(typingWidget->isPaused() && pauseButton->text() == QStringLiteral("Resume"));
    view.restoreFocus();
    assert(pauseButton->hasFocus());  // back from settings, the lesson waits at Resume

    // On the course list the same call goes to the list of lessons.
    view.returnToCourseList();
    view.restoreFocus();
    assert(view.findChild<QListWidget *>(QStringLiteral("lessonList"))->hasFocus());
}

/// Picking a layout in the quick settings is announced at once. The view asks nothing: the window applies the layout
/// and the lesson changes in place (see testLessonsFollowTheKeyboardLayout).
void testQuickSettingsLayoutChoiceIsAnnouncedWithoutAsking() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    auto repository = std::make_shared<JsonLessonContentRepository>(path);
    TeachingView view(repository, std::make_shared<typing::application::ProgressService>(nullptr));
    view.show();
    auto *continueButton = view.findChild<QPushButton *>(QStringLiteral("lessonContinueButton"));
    auto *typingWidget = view.findChild<LiveTypingWidget *>(QStringLiteral("lessonTypingWidget"));
    QAction *spanish = nullptr;
    for (QAction *entry : view.findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"))->actions()) {
        if (entry->data().toString() == QStringLiteral("es")) {
            spanish = entry;
        }
    }
    assert(spanish != nullptr);
    QSignalSpy chosen(&view, &TeachingView::layoutChosen);

    view.startSelectedLesson();
    completeScreen(view, continueButton);  // welcome
    completeScreen(view, continueButton);  // find the J key
    sendCharacter(typingWidget, QLatin1Char('j'));  // a drill under way
    QTimer::singleShot(100, []() { assert(QApplication::activeModalWidget() == nullptr); });  // no "leave this lesson?" box
    spanish->trigger();
    QTest::qWait(200);
    assert(chosen.count() == 1 && chosen.at(0).at(0).toString() == QStringLiteral("es"));
    assert(view.isLessonPageVisible() && typingWidget->attempt()->typedLength() == 1);  // the view itself changed nothing
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testFirstLessonPauseRetryFinishAndReturn();
    testPersonalizedLessonUsesTheBuiltInPassageAtFirst();
    testPersonalizedLessonIsWrittenAroundTheLearnersWeakness();
    testTimedFreeResponsePersonalizedAndKeyFoundScreens();
    testShiftedTargetNeedsShift();
    testScreensUsePresentationFromLessonData();
    testCompletedTickIsGreenUnlessSelected();
    testLessonInstructionsTypeThemselvesOut();
    testLessonsFollowTheKeyboardLayout();
    testKeyboardSettingsLinkPausesTheLesson();
    testQuickSettingsLayoutChoiceIsAnnouncedWithoutAsking();
    return 0;
}
