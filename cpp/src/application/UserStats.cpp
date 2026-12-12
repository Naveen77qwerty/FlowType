#include "application/UserStats.h"

namespace typing::application {

UserStats summarizeUser(const domain::UserProfile& profile, const std::vector<domain::Lesson>& lessons) {
    UserStats stats;
    stats.attempts = profile.totalAttempts();
    stats.averageWpm = profile.averageWpm();
    stats.averageAccuracy = profile.averageAccuracy();

    const domain::Lesson* current = nullptr;
    bool anyFinished = false;
    for (const domain::Lesson& lesson : lessons) {
        if (profile.hasCompletedLesson(lesson.id)) {
            anyFinished = true;
        } else if (!current) {
            current = &lesson;
        }
    }
    if (!anyFinished) {
        return stats;
    }
    if (!current) {
        stats.lessonStanding = LessonStanding::Completed;
        return stats;
    }
    stats.lessonStanding = LessonStanding::InProgress;
    stats.lessonOrder = current->order;
    stats.lessonTitle = current->title;
    return stats;
}

}  // namespace typing::application
