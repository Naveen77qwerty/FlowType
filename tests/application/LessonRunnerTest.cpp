#include "application/LessonRepository.h"
#include "application/LessonRunner.h"
#include "domain/UserProfile.h"

#include <cassert>
#include <memory>
#include <string>
#include <vector>

using typing::application::LessonRepository;
using typing::application::LessonRunner;
using typing::application::ScreenTransition;
using typing::domain::Lesson;
using typing::domain::LessonKind;
using typing::domain::LessonScreen;
using typing::domain::LessonScreenKind;
using typing::domain::UserProfile;

namespace {

class MemoryLessonRepository final : public LessonRepository {
public:
    MemoryLessonRepository() {
        Lesson lesson;
        lesson.id = "home-row";
        lesson.title = "Home Row";
        lesson.order = 1;
        lesson.kind = LessonKind::FocusedPractice;
        lesson.targetKeys = {"f", "j"};
        lesson.instruction = "Place your index fingers on F and J.";
        lesson.fingerGuidance = "Use both index fingers.";
        lesson.screens = {
            {"intro", LessonScreenKind::Instruction, "Find the home keys.", {}},
            {"drill", LessonScreenKind::Typing, "Type the pattern.", "fjfj"},
            {"review", LessonScreenKind::Reflection, "Notice which key needs practice.", {}}};
        lesson.completion.minimumAccuracyPercent = 80.0;
        lesson.completion.minimumTypingScreens = 1;
        lessons_.push_back(lesson);

        Lesson nextLesson = lesson;
        nextLesson.id = "next-row";
        nextLesson.title = "Next Row";
        nextLesson.order = 2;
        lessons_.push_back(nextLesson);

        Lesson reviewLesson = lesson;
        reviewLesson.id = "home-review";
        reviewLesson.title = "Home Row Review";
        reviewLesson.order = 3;
        reviewLesson.kind = LessonKind::CumulativeReview;
        reviewLesson.reviewOf = {"home-row", "next-row"};
        lessons_.push_back(reviewLesson);
    }

    [[nodiscard]] const std::vector<Lesson>& lessons() const noexcept override {
        return lessons_;
    }

private:
    std::vector<Lesson> lessons_;
};

void testSelectAndAdvanceLessonScreens() {
    auto repository = std::make_shared<MemoryLessonRepository>();
    LessonRunner runner(repository);

    assert(runner.currentLesson() == nullptr);
    assert(runner.startLesson("home-row"));
    assert(runner.currentLesson() != nullptr);
    assert(runner.currentLesson()->id == "home-row");
    assert(runner.currentScreenIndex() == 0);
    assert(runner.currentScreen()->kind == LessonScreenKind::Instruction);

    assert(runner.completeCurrentScreen() == ScreenTransition::Advanced);
    assert(runner.currentScreenIndex() == 1);
    assert(runner.currentScreen()->kind == LessonScreenKind::Typing);
    assert(runner.completeCurrentScreen(100.0) == ScreenTransition::Advanced);
    assert(runner.currentScreenIndex() == 2);
    assert(runner.currentScreen()->kind == LessonScreenKind::Reflection);
    assert(runner.completeCurrentScreen() == ScreenTransition::Completed);
    assert(runner.isFinished());
}

void testAccuracyFailureKeepsCurrentScreenForRetry() {
    LessonRunner runner(std::make_shared<MemoryLessonRepository>());
    assert(runner.startLesson("home-row"));
    assert(runner.completeCurrentScreen() == ScreenTransition::Advanced);

    const std::size_t typingScreenIndex = runner.currentScreenIndex();
    assert(runner.completeCurrentScreen(79.9) == ScreenTransition::RetryRequired);
    assert(runner.currentScreenIndex() == typingScreenIndex);
    assert(runner.completedTypingScreens() == 0);
    assert(runner.completeCurrentScreen(80.0) == ScreenTransition::Advanced);
    assert(runner.completedTypingScreens() == 1);
}

void testReturningToCourseListClearsSessionState() {
    LessonRunner runner(std::make_shared<MemoryLessonRepository>());
    assert(runner.startLesson("home-row"));
    assert(runner.completeCurrentScreen() == ScreenTransition::Advanced);
    assert(runner.completeCurrentScreen(100.0) == ScreenTransition::Advanced);

    runner.returnToCourseList();

    assert(runner.currentLesson() == nullptr);
    assert(runner.currentScreen() == nullptr);
    assert(runner.currentScreenIndex() == 0);
    assert(runner.completedTypingScreens() == 0);
    assert(!runner.isFinished());
    assert(runner.startLesson("next-row"));
    assert(runner.currentLesson()->id == "next-row");
    assert(runner.currentScreenIndex() == 0);
}

void testUnknownLessonDoesNotStart() {
    LessonRunner runner(std::make_shared<MemoryLessonRepository>());
    assert(!runner.startLesson("unknown"));
    assert(runner.currentLesson() == nullptr);
}

void testSequentialUnlocksReviewsAndRetakes() {
    LessonRunner runner(std::make_shared<MemoryLessonRepository>());
    UserProfile profile;

    assert(runner.isLessonUnlocked("home-row", profile));
    assert(!runner.isLessonUnlocked("next-row", profile));
    assert(!runner.isLessonUnlocked("home-review", profile));

    profile.recordLessonCompletion("home-row", 91.0);
    assert(runner.isLessonUnlocked("home-row", profile));
    assert(runner.isLessonUnlocked("next-row", profile));
    assert(!runner.isLessonUnlocked("home-review", profile));

    profile.recordLessonCompletion("next-row", 90.0);
    assert(runner.isLessonUnlocked("home-review", profile));
    profile.recordLessonCompletion("home-review", 95.0);
    assert(runner.isLessonUnlocked("home-review", profile));
    assert(!runner.isLessonUnlocked("unknown", profile));
}

}  // namespace

int main() {
    testSelectAndAdvanceLessonScreens();
    testAccuracyFailureKeepsCurrentScreenForRetry();
    testReturningToCourseListClearsSessionState();
    testUnknownLessonDoesNotStart();
    testSequentialUnlocksReviewsAndRetakes();
    return 0;
}
