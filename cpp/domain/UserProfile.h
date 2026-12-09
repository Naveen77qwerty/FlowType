#pragma once

#include "domain/TestResult.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace typing::domain {

struct ProfilePreferences {
    std::string preferredCategory;
    std::string preferredDifficulty;
};

/// Smallest local profile and attempt history value needed by later tasks.
class UserProfile {
public:
    explicit UserProfile(std::string displayName = "Learner")
        : displayName_(displayName.empty() ? "Learner" : std::move(displayName)) {}

    [[nodiscard]] const std::string& displayName() const noexcept { return displayName_; }

    void setDisplayName(std::string name) {
        displayName_ = name.empty() ? "Learner" : std::move(name);
    }

    [[nodiscard]] const ProfilePreferences& preferences() const noexcept { return preferences_; }
    void setPreferences(ProfilePreferences prefs) { preferences_ = std::move(prefs); }

    void addResult(TestResult result) {
        result.normalize();
        history_.push_back(std::move(result));
    }

    void clearHistory() noexcept { history_.clear(); }

    [[nodiscard]] const std::vector<TestResult>& history() const noexcept { return history_; }
    [[nodiscard]] std::size_t totalAttempts() const noexcept { return history_.size(); }

    [[nodiscard]] double averageWpm() const noexcept {
        if (history_.empty()) {
            return 0.0;
        }
        const double sum = std::accumulate(
            history_.begin(), history_.end(), 0.0,
            [](double acc, const TestResult& r) { return acc + r.wpm; });
        return sum / static_cast<double>(history_.size());
    }

    [[nodiscard]] double averageAccuracy() const noexcept {
        if (history_.empty()) {
            return 0.0;
        }
        const double sum = std::accumulate(
            history_.begin(), history_.end(), 0.0,
            [](double acc, const TestResult& r) { return acc + r.accuracy; });
        return sum / static_cast<double>(history_.size());
    }

    [[nodiscard]] double bestWpm() const noexcept {
        double best = 0.0;
        for (const auto& r : history_) {
            best = std::max(best, r.wpm);
        }
        return best;
    }

private:
    std::string displayName_;
    ProfilePreferences preferences_;
    std::vector<TestResult> history_;
};

}  // namespace typing::domain
