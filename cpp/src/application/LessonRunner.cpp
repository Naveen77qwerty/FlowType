#include "application/LessonRunner.h"

#include "domain/Lesson.h"

#include <algorithm>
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

double LessonRunner::lessonAccuracy() const noexcept {
    if (completedTypingScreens_ > 0) {
        return typingAccuracyTotal_ / static_cast<double>(completedTypingScreens_);
    }
    // Lessons made of timed tests or personalised practice are scored on those screens;
    // lessons with no typing at all (free writing) count as fully complete.
    if (ungatedTypedScreens_ > 0) {
        return ungatedAccuracyTotal_ / static_cast<double>(ungatedTypedScreens_);
    }
    return 100.0;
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

void LessonRunner::rebindLesson(std::string_view lessonId) noexcept {
    currentLesson_ = nullptr;
    for (const domain::Lesson& lesson : availableLessons()) {
        if (lesson.id == lessonId) {
            currentLesson_ = &lesson;
            return;
        }
    }
    returnToCourseList();
}

bool LessonRunner::isLessonUnlocked(
    std::string_view lessonId,
    const domain::UserProfile& profile) const noexcept {
    const domain::Lesson* selected = nullptr;
    for (const domain::Lesson& lesson : availableLessons()) {
        if (lesson.id == lessonId) {
            selected = &lesson;
            break;
        }
    }
    if (!selected) {
        return false;
    }
    if (profile.preferences().unlockAllLessons || profile.hasCompletedLesson(selected->id)) {
        return true;
    }

    if (selected->kind == domain::LessonKind::CumulativeReview) {
        return !selected->reviewOf.empty() &&
               std::all_of(
                   selected->reviewOf.begin(), selected->reviewOf.end(),
                   [&profile](const std::string& reviewedLessonId) {
                       return profile.hasCompletedLesson(reviewedLessonId);
                   });
    }

    const domain::Lesson* previous = nullptr;
    for (const domain::Lesson& lesson : availableLessons()) {
        if (lesson.order < selected->order && (!previous || lesson.order > previous->order)) {
            previous = &lesson;
        }
    }
    return !previous || profile.hasCompletedLesson(previous->id);
}

void LessonRunner::returnToCourseList() noexcept {
    currentLesson_ = nullptr;
    currentScreenIndex_ = 0;
    completedTypingScreens_ = 0;
    typingAccuracyTotal_ = 0.0;
    ungatedTypedScreens_ = 0;
    ungatedAccuracyTotal_ = 0.0;
    finished_ = false;
}

bool LessonRunner::meetsAccuracy(const domain::Lesson& lesson, double accuracyPercent) noexcept {
    return std::isfinite(accuracyPercent) &&
           accuracyPercent >= lesson.completion.minimumAccuracyPercent;
}

ScreenTransition LessonRunner::completeCurrentScreen(double accuracyPercent) noexcept {
    const domain::LessonScreen* screen = currentScreen();
    if (!currentLesson_ || !screen) {
        return ScreenTransition::NoActiveLesson;
    }
    if (finished_) {
        return ScreenTransition::Completed;
    }

    if (screen->isAccuracyGated()) {
        if (!meetsAccuracy(*currentLesson_, accuracyPercent)) {
            return ScreenTransition::RetryRequired;
        }
        ++completedTypingScreens_;
        typingAccuracyTotal_ += accuracyPercent;
    } else if ((screen->kind == domain::LessonScreenKind::TimedTest ||
                screen->kind == domain::LessonScreenKind::PersonalizedPractice) &&
               std::isfinite(accuracyPercent)) {
        ++ungatedTypedScreens_;
        ungatedAccuracyTotal_ += accuracyPercent;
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
