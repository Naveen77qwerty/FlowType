#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <string>

namespace typing::domain {

/// Saved summary for completed runs of one lesson.
struct LessonProgress {
    std::string lessonId;
    std::size_t attempts = 0;
    bool completed = false;
    double bestAccuracy = 0.0;
    double latestAccuracy = 0.0;
    std::chrono::system_clock::time_point lastAttemptAt{};

    void normalize() noexcept {
        if (!std::isfinite(bestAccuracy)) {
            bestAccuracy = 0.0;
        }
        if (!std::isfinite(latestAccuracy)) {
            latestAccuracy = 0.0;
        }
        bestAccuracy = std::clamp(bestAccuracy, 0.0, 100.0);
        latestAccuracy = std::clamp(latestAccuracy, 0.0, 100.0);
        if (attempts == 0) {
            completed = false;
            bestAccuracy = 0.0;
            latestAccuracy = 0.0;
            lastAttemptAt = {};
        }
    }
};

}  // namespace typing::domain
