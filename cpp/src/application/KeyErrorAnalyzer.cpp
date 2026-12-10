#include "application/KeyErrorAnalyzer.h"

#include <algorithm>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>

namespace typing::application {

namespace {

struct Aggregate {
    RankedWeakKey ranked;
    std::size_t latestErrorOrder = 0;
};

std::size_t errorCount(const RankedWeakKey& key) {
    return key.substitutions + key.misses;
}

std::string buildReason(const RankedWeakKey& key) {
    std::ostringstream reason;
    reason << key.errorCount << " errors (" << key.substitutions << " substitutions + "
           << key.misses << " misses) across " << key.presentations << " presentations ("
           << std::fixed << std::setprecision(1) << key.errorRate * 100.0
           << "%); " << key.correctedMistakes << " mistakes were corrected.";
    return reason.str();
}

}  // namespace

KeyErrorReport KeyErrorAnalyzer::analyze(
    const domain::UserProfile& profile,
    KeyErrorAnalyzerConfig config) const {
    const std::size_t window = std::max<std::size_t>(1, config.recentAttemptWindow);
    const std::size_t minimumExposures = std::max<std::size_t>(1, config.minimumExposures);
    const auto& history = profile.history();
    const std::size_t firstIndex = history.size() > window ? history.size() - window : 0;

    KeyErrorReport report;
    report.attemptsAnalyzed = history.size() - firstIndex;
    std::map<std::string, Aggregate> aggregates;

    for (std::size_t resultIndex = firstIndex; resultIndex < history.size(); ++resultIndex) {
        const domain::TestResult& result = history[resultIndex];
        for (const domain::KeyErrorSummary& summary : result.keyErrors) {
            if (summary.expectedKey.empty() || summary.exposures == 0) {
                continue;
            }
            Aggregate& aggregate = aggregates[summary.expectedKey];
            RankedWeakKey& key = aggregate.ranked;
            key.expectedKey = summary.expectedKey;
            key.presentations += summary.exposures;
            key.substitutions += summary.substitutions;
            key.misses += summary.misses;
            key.correctedMistakes += summary.correctedMistakes;
            if (summary.substitutions + summary.misses > 0) {
                key.mostRecentErrorAt = result.completedAt;
                aggregate.latestErrorOrder = resultIndex;
            }
        }
    }

    std::vector<Aggregate> candidates;
    for (auto& [keyName, aggregate] : aggregates) {
        (void)keyName;
        RankedWeakKey& key = aggregate.ranked;
        if (key.presentations < minimumExposures || errorCount(key) == 0) {
            continue;
        }
        key.errorCount = errorCount(key);
        key.errorRate = static_cast<double>(key.errorCount) /
                        static_cast<double>(key.presentations);
        key.reason = buildReason(key);
        candidates.push_back(std::move(aggregate));
    }

    report.sufficientData = !candidates.empty();
    std::sort(candidates.begin(), candidates.end(), [](const Aggregate& left, const Aggregate& right) {
        if (left.ranked.errorRate != right.ranked.errorRate) {
            return left.ranked.errorRate > right.ranked.errorRate;
        }
        if (left.ranked.mostRecentErrorAt != right.ranked.mostRecentErrorAt) {
            return left.ranked.mostRecentErrorAt > right.ranked.mostRecentErrorAt;
        }
        if (left.latestErrorOrder != right.latestErrorOrder) {
            return left.latestErrorOrder > right.latestErrorOrder;
        }
        return left.ranked.expectedKey < right.ranked.expectedKey;
    });

    report.rankedWeakKeys.reserve(candidates.size());
    for (Aggregate& candidate : candidates) {
        report.rankedWeakKeys.push_back(std::move(candidate.ranked));
    }
    return report;
}

}  // namespace typing::application
