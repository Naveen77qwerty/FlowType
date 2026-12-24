#pragma once

#include "application/ProgressRepository.h"
#include "application/UserDirectory.h"
#include "domain/TestResult.h"
#include "domain/UserProfile.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace typing::application {

/// Coordinates in-memory profile/history state with local persistence.
/// Persistence errors are reported without discarding the active session.
///
/// Built from one repository it serves a single user. Built with forUsers() it serves several, each with their own
/// saved profile; profile() and every recording method act on the active one.
class ProgressService {
public:
    explicit ProgressService(std::shared_ptr<ProgressRepository> repository);

    /// A service for every user in `directory`.
    [[nodiscard]] static std::shared_ptr<ProgressService> forUsers(std::shared_ptr<UserDirectory> directory);

    [[nodiscard]] const domain::UserProfile& profile() const noexcept { return learners_[active_].profile; }
    [[nodiscard]] const std::string& lastWarning() const noexcept { return lastWarning_; }

    [[nodiscard]] std::size_t userCount() const noexcept { return learners_.size(); }
    [[nodiscard]] std::size_t activeUserIndex() const noexcept { return active_; }
    /// `index` must be below userCount().
    [[nodiscard]] const domain::UserProfile& userProfile(std::size_t index) const { return learners_[index].profile; }

    /// Adds a user with an empty profile and makes them the active one. Fails, adding nobody, when the name is blank
    /// or already taken (ignoring case), or when this service has no user directory.
    [[nodiscard]] ProgressSaveResult addUser(std::string name);

    /// Makes the user at `index` the active one and remembers the choice.
    [[nodiscard]] ProgressSaveResult switchUser(std::size_t index);

    /// Records a completed result in memory and attempts to persist it. `observations`, what the attempt showed about
    /// each key and run of letters, teach the learner's skill model in the same save.
    [[nodiscard]] ProgressSaveResult recordResult(domain::TestResult result,
                                                  const domain::AttemptObservations &observations = {});

    /// Teaches the skill model from an attempt that is not saved as a result (a lesson screen), and saves it.
    [[nodiscard]] ProgressSaveResult recordObservations(const domain::AttemptObservations &observations);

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
    struct Learner {
        std::string id;  ///< Empty when there is no user directory.
        std::shared_ptr<ProgressRepository> repository;
        domain::UserProfile profile;
    };

    void useDirectory(std::shared_ptr<UserDirectory> directory);
    [[nodiscard]] ProgressSaveResult saveRoster();
    [[nodiscard]] Learner& active() noexcept { return learners_[active_]; }

    std::shared_ptr<UserDirectory> directory_;
    std::vector<Learner> learners_;  // never empty
    std::size_t active_ = 0;
    std::string lastWarning_;
};

}  // namespace typing::application
