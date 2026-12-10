#pragma once

#include "application/ProgressRepository.h"
#include "domain/TestResult.h"
#include "domain/UserProfile.h"

#include <memory>
#include <string>

namespace typing::application {

/// Coordinates in-memory profile/history state with local persistence.
/// Persistence errors are reported without discarding the active session.
class ProgressService {
public:
    explicit ProgressService(std::shared_ptr<ProgressRepository> repository);

    [[nodiscard]] const domain::UserProfile& profile() const noexcept { return profile_; }
    [[nodiscard]] const std::string& lastWarning() const noexcept { return lastWarning_; }

    /// Records a completed result in memory and attempts to persist it.
    [[nodiscard]] ProgressSaveResult recordResult(domain::TestResult result);

    /// Updates saved preferences in memory and attempts to persist them.
    [[nodiscard]] ProgressSaveResult updatePreferences(domain::ProfilePreferences preferences);

    /// Records a completed lesson run and saves its latest/best accuracy summary.
    [[nodiscard]] ProgressSaveResult recordLessonCompletion(
        std::string lessonId,
        double accuracy,
        std::chrono::system_clock::time_point completedAt = std::chrono::system_clock::now());

    /// Clears saved attempt history both in memory and in the repository.
    [[nodiscard]] ProgressSaveResult clearHistory();

private:
    std::shared_ptr<ProgressRepository> repository_;
    domain::UserProfile profile_;
    std::string lastWarning_;
};

}  // namespace typing::application
