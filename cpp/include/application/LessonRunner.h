#pragma once

#include "application/LessonRepository.h"
#include "domain/UserProfile.h"

#include <cstddef>
#include <memory>
#include <string_view>

namespace typing::application {

enum class ScreenTransition {
    Advanced,
    RetryRequired,
    Completed,
    NoActiveLesson,
};

/// Tracks selection and screen order for one lesson session without storing progress.
class LessonRunner {
public:
    explicit LessonRunner(std::shared_ptr<const LessonRepository> repository);

    [[nodiscard]] const std::vector<domain::Lesson>& availableLessons() const noexcept;
    [[nodiscard]] const domain::Lesson* currentLesson() const noexcept;
    [[nodiscard]] const domain::LessonScreen* currentScreen() const noexcept;
    [[nodiscard]] std::size_t currentScreenIndex() const noexcept { return currentScreenIndex_; }
    [[nodiscard]] int completedTypingScreens() const noexcept { return completedTypingScreens_; }
    [[nodiscard]] double lessonAccuracy() const noexcept;
    [[nodiscard]] bool isFinished() const noexcept { return finished_; }

    [[nodiscard]] bool startLesson(std::string_view lessonId);
    [[nodiscard]] bool isLessonUnlocked(
        std::string_view lessonId,
        const domain::UserProfile& profile) const noexcept;
    void returnToCourseList() noexcept;
    /// Points the runner at the lesson with this id again after the repository rebuilt its lessons (for another
    /// keyboard layout): the screen the learner is on, and the scores of the screens before it, are kept. If the lesson
    /// is gone the runner returns to the course list.
    void rebindLesson(std::string_view lessonId) noexcept;
    [[nodiscard]] ScreenTransition completeCurrentScreen(double accuracyPercent = 100.0) noexcept;

    /// The single pass/fail rule for accuracy-gated typing screens in a lesson.
    [[nodiscard]] static bool meetsAccuracy(const domain::Lesson& lesson, double accuracyPercent) noexcept;

private:
    std::shared_ptr<const LessonRepository> repository_;
    const domain::Lesson* currentLesson_ = nullptr;
    std::size_t currentScreenIndex_ = 0;
    int completedTypingScreens_ = 0;
    double typingAccuracyTotal_ = 0.0;
    int ungatedTypedScreens_ = 0;
    double ungatedAccuracyTotal_ = 0.0;
    bool finished_ = false;
};

}  // namespace typing::application
