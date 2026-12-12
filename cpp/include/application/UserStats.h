#pragma once

#include "domain/Lesson.h"
#include "domain/UserProfile.h"

#include <cstddef>
#include <string>
#include <vector>

namespace typing::application {

enum class LessonStanding {
    NotStarted,  ///< No lesson finished yet.
    InProgress,  ///< Some lessons finished; `lessonOrder` and `lessonTitle` name the one they are on.
    Completed,   ///< Every lesson finished.
};

/// What the user list shows for one user.
struct UserStats {
    std::size_t attempts = 0;      ///< Saved practice attempts; the two averages are 0 when there are none.
    double averageWpm = 0.0;
    double averageAccuracy = 0.0;  ///< Percent.
    LessonStanding lessonStanding = LessonStanding::NotStarted;
    int lessonOrder = 0;
    std::string lessonTitle;
};

/// `lessons` must be in course order: the lesson a user is on is the first one they have not finished.
[[nodiscard]] UserStats summarizeUser(const domain::UserProfile& profile, const std::vector<domain::Lesson>& lessons);

}  // namespace typing::application
