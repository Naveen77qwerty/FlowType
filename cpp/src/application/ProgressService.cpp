#include "application/ProgressService.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace typing::application {

namespace {

std::string trimmed(const std::string& text) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    const auto first = std::find_if_not(text.begin(), text.end(), isSpace);
    const auto last = std::find_if_not(text.rbegin(), text.rend(), isSpace).base();
    return first < last ? std::string(first, last) : std::string();
}

bool sameName(const std::string& a, const std::string& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) {
        return std::tolower(x) == std::tolower(y);
    });
}

}  // namespace

ProgressService::ProgressService(std::shared_ptr<ProgressRepository> repository) {
    Learner learner{{}, std::move(repository), domain::UserProfile{}};
    if (learner.repository) {
        ProgressLoadResult loaded = learner.repository->load();
        learner.profile = std::move(loaded.profile);
        lastWarning_ = std::move(loaded.warningMessage);
    }
    learners_.push_back(std::move(learner));
}

std::shared_ptr<ProgressService> ProgressService::forUsers(std::shared_ptr<UserDirectory> directory) {
    auto service = std::make_shared<ProgressService>(nullptr);
    service->useDirectory(std::move(directory));
    return service;
}

void ProgressService::useDirectory(std::shared_ptr<UserDirectory> directory) {
    directory_ = std::move(directory);
    const UserRoster roster = directory_->load();
    learners_.clear();
    lastWarning_ = roster.warning;
    for (const std::string& id : roster.ids) {
        Learner learner{id, directory_->repositoryFor(id), domain::UserProfile{}};
        ProgressLoadResult loaded = learner.repository->load();
        learner.profile = std::move(loaded.profile);
        if (!loaded.warningMessage.empty()) {
            lastWarning_ += (lastWarning_.empty() ? "" : " ") + loaded.warningMessage;
        }
        if (id == roster.activeId) {
            active_ = learners_.size();
        }
        learners_.push_back(std::move(learner));
    }
}

ProgressSaveResult ProgressService::saveRoster() {
    UserRoster roster;
    for (const Learner& learner : learners_) {
        roster.ids.push_back(learner.id);
    }
    roster.activeId = learners_[active_].id;
    ProgressSaveResult result = directory_->save(roster);
    lastWarning_ = result.ok ? std::string() : result.errorMessage;
    return result;
}

ProgressSaveResult ProgressService::addUser(std::string name) {
    if (!directory_) {
        return {false, "This profile has no place to keep more than one user."};
    }
    name = trimmed(name);
    if (name.empty()) {
        return {false, "Enter a name for the new user."};
    }
    for (const Learner& learner : learners_) {
        if (sameName(learner.profile.displayName(), name)) {
            return {false, "A user named \"" + learner.profile.displayName() + "\" already exists."};
        }
    }

    std::string id;
    for (std::size_t n = learners_.size() + 1; id.empty(); ++n) {
        const std::string candidate = "user-" + std::to_string(n);
        if (std::none_of(learners_.begin(), learners_.end(),
                         [&candidate](const Learner& learner) { return learner.id == candidate; })) {
            id = candidate;
        }
    }
    Learner learner{id, directory_->repositoryFor(id), domain::UserProfile(name)};
    const ProgressSaveResult saved = learner.repository->save(learner.profile);
    if (!saved.ok) {
        lastWarning_ = saved.errorMessage;
        return saved;
    }
    learners_.push_back(std::move(learner));
    active_ = learners_.size() - 1;
    return saveRoster();
}

ProgressSaveResult ProgressService::switchUser(std::size_t index) {
    if (index >= learners_.size()) {
        return {false, "That user does not exist."};
    }
    if (index == active_) {
        return {true, {}};
    }
    active_ = index;
    return directory_ ? saveRoster() : ProgressSaveResult{true, {}};
}

ProgressSaveResult ProgressService::recordResult(domain::TestResult result,
                                                 const domain::AttemptObservations &observations) {
    active().profile.addResult(std::move(result));
    if (!observations.keys.empty()) {
        active().profile.skills().record(observations);
    }
    if (!active().repository) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = active().repository->save(active().profile);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::recordObservations(const domain::AttemptObservations &observations) {
    if (observations.keys.empty()) {
        return {true, {}};
    }
    active().profile.skills().record(observations);
    if (!active().repository) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = active().repository->save(active().profile);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::updatePreferences(domain::ProfilePreferences preferences) {
    active().profile.setPreferences(std::move(preferences));
    if (!active().repository) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = active().repository->save(active().profile);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::recordLessonCompletion(
    std::string lessonId,
    double accuracy,
    std::chrono::system_clock::time_point completedAt) {
    active().profile.recordLessonCompletion(std::move(lessonId), accuracy, completedAt);
    if (!active().repository) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = active().repository->save(active().profile);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::clearHistory() {
    active().profile.clearHistory();
    if (!active().repository) {
        return {true, {}};
    }
    ProgressSaveResult clearResult = active().repository->clear();
    if (!clearResult.ok) {
        lastWarning_ = clearResult.errorMessage;
        return clearResult;
    }
    ProgressSaveResult saveResult = active().repository->save(active().profile);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

}  // namespace typing::application
