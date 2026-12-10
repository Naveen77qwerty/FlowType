#include "application/ProgressService.h"

#include <utility>

namespace typing::application {

ProgressService::ProgressService(std::shared_ptr<ProgressRepository> repository)
    : repository_(std::move(repository)) {
    if (repository_) {
        ProgressLoadResult loaded = repository_->load();
        profile_ = std::move(loaded.profile);
        lastWarning_ = std::move(loaded.warningMessage);
    }
}

ProgressSaveResult ProgressService::recordResult(domain::TestResult result) {
    profile_.addResult(std::move(result));
    if (!repository_) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = repository_->save(profile_);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::updatePreferences(domain::ProfilePreferences preferences) {
    profile_.setPreferences(std::move(preferences));
    if (!repository_) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = repository_->save(profile_);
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
    profile_.recordLessonCompletion(std::move(lessonId), accuracy, completedAt);
    if (!repository_) {
        return {true, {}};
    }
    ProgressSaveResult saveResult = repository_->save(profile_);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

ProgressSaveResult ProgressService::clearHistory() {
    profile_.clearHistory();
    if (!repository_) {
        return {true, {}};
    }
    ProgressSaveResult clearResult = repository_->clear();
    if (!clearResult.ok) {
        lastWarning_ = clearResult.errorMessage;
        return clearResult;
    }
    ProgressSaveResult saveResult = repository_->save(profile_);
    if (!saveResult.ok) {
        lastWarning_ = saveResult.errorMessage;
    } else {
        lastWarning_.clear();
    }
    return saveResult;
}

}  // namespace typing::application
