#include "application/LessonRunner.h"

#include "domain/Lesson.h"

#include <cmath>
#include <utility>

namespace typing::application {

LessonRunner::LessonRunner(std::shared_ptr<const LessonRepository> repository)
    : repository_(std::move(repository)) {}

const std::vector<domain::Lesson>& LessonRunner::availableLessons() const noexcept {
    static const std::vector<domain::Lesson> emptyLessons;
    return repository_ ? repository_->lessons() : emptyLessons;
}

const domain::Lesson* LessonRunner::currentLesson() const noexcept {
    return currentLesson_;
}

const domain::LessonScreen* LessonRunner::currentScreen() const noexcept {
    if (!currentLesson_ || currentScreenIndex_ >= currentLesson_->screens.size()) {
        return nullptr;
    }
    return &currentLesson_->screens[currentScreenIndex_];
}

bool LessonRunner::startLesson(std::string_view lessonId) {
    returnToCourseList();
    for (const domain::Lesson& lesson : availableLessons()) {
        if (lesson.id == lessonId) {
            currentLesson_ = &lesson;
            return true;
        }
    }
    return false;
}

void LessonRunner::returnToCourseList() noexcept {
    currentLesson_ = nullptr;
    currentScreenIndex_ = 0;
    completedTypingScreens_ = 0;
    finished_ = false;
}

ScreenTransition LessonRunner::completeCurrentScreen(double accuracyPercent) noexcept {
    const domain::LessonScreen* screen = currentScreen();
    if (!currentLesson_ || !screen) {
        return ScreenTransition::NoActiveLesson;
    }
    if (finished_) {
        return ScreenTransition::Completed;
    }

    if (screen->kind == domain::LessonScreenKind::Typing) {
        if (!std::isfinite(accuracyPercent) ||
            accuracyPercent < currentLesson_->completion.minimumAccuracyPercent) {
            return ScreenTransition::RetryRequired;
        }
        ++completedTypingScreens_;
    }

    if (currentScreenIndex_ + 1 < currentLesson_->screens.size()) {
        ++currentScreenIndex_;
        return ScreenTransition::Advanced;
    }

    if (completedTypingScreens_ < currentLesson_->completion.minimumTypingScreens) {
        return ScreenTransition::RetryRequired;
    }
    finished_ = true;
    return ScreenTransition::Completed;
}

}  // namespace typing::application
