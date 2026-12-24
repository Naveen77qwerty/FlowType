#pragma once

#include "domain/TestResult.h"
#include "domain/LessonProgress.h"
#include "domain/SkillModel.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <numeric>
#include <string>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace typing::domain {

/// Every colour theme a profile can name, the default first. ui/Theme.h gives each one its colours.
inline constexpr std::array<std::string_view, 7> kColorSchemes{"monochrome", "color", "paper", "ocean",
                                                               "forest", "plum", "contrast"};

/// The text sizes Settings offers, in pixels: every pixel from 12 to 24.
inline constexpr std::array<int, 13> kTextSizesPx{12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};

struct ProfilePreferences {
    std::string preferredCategory;
    std::string preferredDifficulty;
    /// Body text size in pixels, one of kTextSizesPx; headings keep their proportion to it. 0 keeps the system's size.
    int textSizePx = 0;
    /// Empty means the system default font.
    std::string fontFamily;
    /// One of kColorSchemes: "monochrome" (the default), "color" (the original teal look) or one of the other themes.
    /// Anything else is treated as monochrome when loaded.
    std::string colorScheme = "monochrome";
    /// "system" (the default, follows the desktop), "light" or "dark". Anything else is treated as system when loaded.
    std::string appearance = "system";
    /// The app's accent as "#rrggbb": buttons, focus, selections and the next key. "" keeps the theme's own accent.
    std::string accentColor;
    /// "rounded" (the default) or "square": the corners of cards and controls. Anything else is treated as rounded.
    std::string cornerStyle = "rounded";
    /// "comfortable" (the default) or "compact": the room around and inside cards and controls. Anything else is
    /// treated as comfortable.
    std::string density = "comfortable";
    /// Keyboard accent per finger as "#rrggbb", in the order pinky, ring, middle, index, thumb; "" keeps the colour
    /// the scheme gives that finger. Always five entries.
    std::vector<std::string> fingerAccents = std::vector<std::string>(5);
    /// Id of the keyboard layout the app draws and teaches ("us", "es", ...); see KeyboardLayout::byId.
    std::string keyboardLayout = "us";
    /// Font files the learner added (.ttf, .otf, .ttc); loaded again on every start.
    std::vector<std::string> customFontFiles;
    bool showCharacterFeedback = true;
    bool soundEnabled = false;
    /// For testing: every lesson opens without finishing the ones before it.
    bool unlockAllLessons = false;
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

    /// Clears saved attempts and what personalized practice learned from them.
    void clearHistory() noexcept {
        history_.clear();
        skills_ = SkillModel{};
    }

    /// What personalized practice has learned about this learner's typing.
    [[nodiscard]] const SkillModel& skills() const noexcept { return skills_; }
    [[nodiscard]] SkillModel& skills() noexcept { return skills_; }

    [[nodiscard]] const std::vector<TestResult>& history() const noexcept { return history_; }
    [[nodiscard]] std::size_t totalAttempts() const noexcept { return history_.size(); }

    void recordLessonCompletion(
        std::string lessonId,
        double accuracy,
        std::chrono::system_clock::time_point completedAt = std::chrono::system_clock::now()) {
        if (lessonId.empty()) {
            throw std::invalid_argument("Lesson progress requires a non-empty lesson ID");
        }
        if (!std::isfinite(accuracy)) {
            accuracy = 0.0;
        }
        accuracy = std::clamp(accuracy, 0.0, 100.0);

        auto *progress = lessonProgressFor(lessonId);
        if (!progress) {
            lessonProgress_.push_back({std::move(lessonId)});
            progress = &lessonProgress_.back();
        }
        ++progress->attempts;
        progress->completed = true;
        progress->bestAccuracy = std::max(progress->bestAccuracy, accuracy);
        progress->latestAccuracy = accuracy;
        progress->lastAttemptAt = completedAt;
    }

    /// Restores one record from local storage. Duplicate IDs replace the earlier record.
    void restoreLessonProgress(LessonProgress progress) {
        if (progress.lessonId.empty()) {
            return;
        }
        progress.normalize();
        auto *existing = lessonProgressFor(progress.lessonId);
        if (existing) {
            *existing = std::move(progress);
        } else {
            lessonProgress_.push_back(std::move(progress));
        }
    }

    [[nodiscard]] const std::vector<LessonProgress>& lessonProgress() const noexcept {
        return lessonProgress_;
    }

    [[nodiscard]] const LessonProgress *lessonProgressFor(std::string_view lessonId) const noexcept {
        for (const LessonProgress &progress : lessonProgress_) {
            if (progress.lessonId == lessonId) {
                return &progress;
            }
        }
        return nullptr;
    }

    [[nodiscard]] LessonProgress *lessonProgressFor(std::string_view lessonId) noexcept {
        for (LessonProgress &progress : lessonProgress_) {
            if (progress.lessonId == lessonId) {
                return &progress;
            }
        }
        return nullptr;
    }

    [[nodiscard]] bool hasCompletedLesson(std::string_view lessonId) const noexcept {
        const LessonProgress *progress = lessonProgressFor(lessonId);
        return progress && progress->completed;
    }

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
    std::vector<LessonProgress> lessonProgress_;
    SkillModel skills_;
};

}  // namespace typing::domain
