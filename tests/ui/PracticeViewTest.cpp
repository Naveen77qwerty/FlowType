#include "application/PracticeContentPool.h"
#include "application/LessonRepository.h"
#include "application/ProgressService.h"
#include "ui/LiveTypingWidget.h"
#include "ui/PracticeView.h"

#include <QApplication>
#include <QKeyEvent>
#include <QAction>
#include <QMenu>
#include <QPushButton>
#include <QSignalSpy>

#include <algorithm>
#include <cassert>
#include <memory>
#include <utility>
#include <vector>

using typing::application::PracticeContentPool;
using typing::application::LessonRepository;
using typing::application::ProgressService;
using typing::domain::PracticeDifficulty;
using typing::domain::Lesson;
using typing::domain::PracticePrompt;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::ui::PracticeView;

namespace {

class MemoryLessonRepository final : public LessonRepository {
public:
    explicit MemoryLessonRepository(std::vector<Lesson> lessons) : lessons_(std::move(lessons)) {}
    const std::vector<Lesson>& lessons() const noexcept override { return lessons_; }

private:
    std::vector<Lesson> lessons_;
};

void sendKey(QWidget *target, Qt::Key key, const QString &text = {}) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
    QApplication::sendEvent(target, &event);
}

void testMetricsCompletionRetryAndNewPrompt() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{
            {"p1", "everyday", PracticeDifficulty::Easy, "ab"},
            {"p2", "everyday", PracticeDifficulty::Easy, "cd"},
        },
        1ULL);

    PracticeView view(pool);
    view.show();

    auto *typing = view.typingWidget();
    assert(typing != nullptr);
    assert(typing->attempt().has_value());
    const std::string firstPrompt = typing->attempt()->promptUtf8();

    // Initial state.
    assert(!view.isSummaryVisible());
    assert(view.wpmText() == QStringLiteral("0.0 WPM"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.timeText() == QStringLiteral("0.0s"));

    // Type one correct char and one wrong char -> live metrics update immediately.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    assert(view.accuracyText() == QStringLiteral("100.0%"));
    assert(view.errorsText() == QStringLiteral("0"));
    assert(!view.isSummaryVisible());

    sendKey(typing, Qt::Key_Z, QStringLiteral("z"));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.errorsText() == QStringLiteral("1"));
    assert(view.accuracyText() == QStringLiteral("50.0%"));
    assert(view.summaryText().contains(QStringLiteral("Accuracy: 50.0%")));
    assert(view.summaryText().contains(QStringLiteral("Current errors: 1")));

    // Retry resets state cleanly and hides summary while keeping the same prompt.
    view.restartPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(!typing->attempt()->isComplete());
    assert(typing->attempt()->promptUtf8() == firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(typing->attempt()->errorEvents() == 0);
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
    assert(view.timeText() == QStringLiteral("0.0s"));

    // Type perfectly and complete.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    sendKey(typing, Qt::Key_B, QString::fromStdString(firstPrompt.substr(1, 1)));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.accuracyText() == QStringLiteral("100.0%"));
    assert(view.errorsText() == QStringLiteral("0"));

    // Load new prompt switches prompt and resets state cleanly.
    view.loadNextPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(typing->attempt()->promptUtf8() != firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
}

void testAdaptiveRecommendationCanBeDismissedOrStartedAndSaved() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{
            {"focused", "everyday", PracticeDifficulty::Easy, "a safe path"},
            {"regular", "everyday", PracticeDifficulty::Easy, "calm day"},
        },
        23ULL);
    auto progress = std::make_shared<ProgressService>(nullptr);
    TestResult prior;
    prior.mode = SessionMode::Practice;
    prior.keyErrors.push_back({"a", 8, 4, 0, 1});
    assert(progress->recordResult(std::move(prior)).ok);
    assert(progress->recordLessonCompletion("home", 90.0).ok);

    Lesson home;
    home.id = "home";
    home.targetKeys = {"s"};
    auto lessons = std::make_shared<MemoryLessonRepository>(std::vector<Lesson>{home});
    PracticeView view(content, progress, lessons);
    view.show();

    auto *recommend = view.findChild<QPushButton *>(QStringLiteral("adaptiveRecommendButton"));
    auto *start = view.findChild<QPushButton *>(QStringLiteral("adaptiveStartButton"));
    auto *dismiss = view.findChild<QPushButton *>(QStringLiteral("adaptiveDismissButton"));
    assert(recommend != nullptr && start != nullptr && dismiss != nullptr);
    assert(view.typingWidget()->attempt().has_value());
    const std::string originalPrompt = view.typingWidget()->attempt()->promptUtf8();

    recommend->click();
    assert(view.isAdaptiveDrillVisible());
    assert(view.adaptiveDrillText().contains(QStringLiteral("Focus on a")));
    assert(view.adaptiveDrillText().contains(QStringLiteral("learned keys: s")));
    dismiss->click();
    assert(!view.isAdaptiveDrillVisible());
    assert(view.typingWidget()->attempt()->promptUtf8() == originalPrompt);

    recommend->click();
    assert(view.isAdaptiveDrillVisible());
    start->click();
    assert(!view.isAdaptiveDrillVisible());
    assert(view.typingWidget()->attempt()->promptUtf8() == "calm day");

    const QString text = QString::fromStdString(view.typingWidget()->attempt()->promptUtf8());
    for (QChar character : text) {
        QKeyEvent event(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, QString(character));
        QApplication::sendEvent(view.typingWidget(), &event);
    }
    assert(view.typingWidget()->attempt()->isComplete());
    assert(progress->profile().history().back().contextId == "adaptive:regular");
    assert(!progress->profile().history().back().keyErrors.empty());
    assert(progress->profile().skills().sessions() == 1);  // the attempt also taught the skill model
}

// Once the skill model has enough evidence, the drill on offer is written around the learner's weakness and says so;
// starting it types that passage.
void testAdaptiveDrillIsWrittenFromTheSkillModel() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"regular", "everyday", PracticeDifficulty::Easy, "calm day"}}, 31ULL);
    auto progress = std::make_shared<ProgressService>(nullptr);
    typing::domain::AttemptObservations seen;
    seen.keys = {{"a", 40, 1, 0, 0.0, 0}, {"s", 40, 1, 0, 0.0, 0}, {"d", 40, 1, 0, 0.0, 0}, {"e", 40, 1, 0, 0.0, 0},
                 {"t", 40, 1, 0, 0.0, 0}, {"k", 40, 12, 0, 0.0, 0}, {"space", 40, 0, 0, 0.0, 0}};
    for (int i = 0; i < 3; ++i) {
        assert(progress->recordObservations(seen).ok);
    }
    PracticeView view(content, progress, std::make_shared<MemoryLessonRepository>(std::vector<Lesson>{}));
    view.show();
    view.findChild<QPushButton *>(QStringLiteral("adaptiveRecommendButton"))->click();
    assert(view.isAdaptiveDrillVisible());
    assert(view.adaptiveDrillText().contains(QStringLiteral("Focus on")));
    assert(view.adaptiveDrillText().contains(QStringLiteral("you miss it")));
    view.findChild<QPushButton *>(QStringLiteral("adaptiveStartButton"))->click();
    const std::string passage = view.typingWidget()->attempt()->promptUtf8();
    assert(passage != "calm day" && passage.size() > 60);
    assert(std::count(passage.begin(), passage.end(), 'k') >= 6);
}

}  // namespace

/// The keyboard settings link asks the window for settings and pauses the passage, so time in settings is not
/// counted; coming back to the view carries on.
void testKeyboardSettingsLinkPausesThePassageUntilShownAgain() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "abcd"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    auto *typing = view.typingWidget();
    QKeyEvent key(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QApplication::sendEvent(typing, &key);
    assert(typing->attempt()->state() == typing::domain::AttemptState::InProgress);

    auto *allSettings = view.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"));
    assert(allSettings != nullptr);
    QSignalSpy asked(&view, &PracticeView::settingsRequested);
    allSettings->trigger();  // "All settings..." in the keyboard's quick settings
    assert(asked.count() == 1);
    assert(typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::Paused);

    view.hide();
    view.show();  // back from settings
    assert(!typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::InProgress);

    // Before the first keystroke the passage is held too (no typing behind the settings page), and freed on return.
    PracticeView idle(pool);
    idle.show();
    QSignalSpy askedIdle(&idle, &PracticeView::settingsRequested);
    idle.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    assert(askedIdle.count() == 1 && idle.typingWidget()->isPaused());
    idle.hide();
    idle.show();
    assert(!idle.typingWidget()->isPaused());
}

/// Picking a layout in the quick settings is passed on, and the passage carries on: nothing is paused or reset.
void testQuickSettingsLayoutChoiceKeepsThePassage() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "abcd"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    auto *typing = view.typingWidget();
    QKeyEvent key(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QApplication::sendEvent(typing, &key);
    QSignalSpy chosen(&view, &PracticeView::layoutChosen);
    QAction *spanish = nullptr;
    for (QAction *entry : view.findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"))->actions()) {
        if (entry->data().toString() == QStringLiteral("es")) {
            spanish = entry;
        }
    }
    assert(spanish != nullptr);
    spanish->trigger();
    assert(chosen.count() == 1 && chosen.at(0).at(0).toString() == QStringLiteral("es"));
    assert(!typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::InProgress);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testKeyboardSettingsLinkPausesThePassageUntilShownAgain();
    testQuickSettingsLayoutChoiceKeepsThePassage();
    testMetricsCompletionRetryAndNewPrompt();
    testAdaptiveRecommendationCanBeDismissedOrStartedAndSaved();
    testAdaptiveDrillIsWrittenFromTheSkillModel();
    return 0;
}
