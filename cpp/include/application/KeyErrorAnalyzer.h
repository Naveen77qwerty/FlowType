#pragma once

#include "domain/UserProfile.h"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace typing::application {

struct KeyErrorAnalyzerConfig {
    std::size_t recentAttemptWindow = 20;
    std::size_t minimumExposures = 3;
};

struct RankedWeakKey {
    std::string expectedKey;
    std::size_t presentations = 0;
    std::size_t substitutions = 0;
    std::size_t misses = 0;
    std::size_t correctedMistakes = 0;
    std::size_t errorCount = 0;
    double errorRate = 0.0;
    std::chrono::system_clock::time_point mostRecentErrorAt{};
    std::string reason;
};

struct KeyErrorReport {
    std::vector<RankedWeakKey> rankedWeakKeys;
    std::size_t attemptsAnalyzed = 0;
    bool sufficientData = false;
};

/// Explainable, offline analysis over recent saved attempt summaries.
class KeyErrorAnalyzer {
public:
    [[nodiscard]] KeyErrorReport analyze(
        const domain::UserProfile& profile,
        KeyErrorAnalyzerConfig config = {}) const;
};

}  // namespace typing::application
