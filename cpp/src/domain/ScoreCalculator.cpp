#include "domain/ScoreCalculator.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace typing::domain {

ScoreMetrics ScoreCalculator::evaluate(
    const Attempt& attempt,
    Attempt::TimePoint now) noexcept {
    ScoreMetrics metrics;
    metrics.promptLength = attempt.promptLength();
    metrics.typedLength = attempt.typedLength();
    metrics.correctCharacters = attempt.correctCharacters();
    metrics.incorrectCharacters = attempt.incorrectCharacters();
    metrics.missedCharacters = attempt.remainingLength();
    metrics.errorEvents = attempt.errorEvents();
    metrics.correctedCharacters =
        (metrics.errorEvents >= metrics.incorrectCharacters)
            ? (metrics.errorEvents - metrics.incorrectCharacters)
            : 0;

    const double rawDuration = attempt.elapsedSeconds(now);
    metrics.durationSeconds =
        (std::isfinite(rawDuration) && rawDuration > 0.0) ? rawDuration : 0.0;

    if (metrics.typedLength > 0) {
        const double rawAccuracy =
            100.0 * static_cast<double>(metrics.correctCharacters) /
            static_cast<double>(metrics.typedLength);
        metrics.accuracy = std::isfinite(rawAccuracy)
                               ? std::clamp(rawAccuracy, 0.0, 100.0)
                               : 0.0;
    } else {
        metrics.accuracy = 0.0;
    }

    if (metrics.durationSeconds >= kMinScoringDurationSeconds) {
        const double minutes = metrics.durationSeconds / 60.0;
        const double rawWpm =
            (static_cast<double>(metrics.typedLength) / kCharactersPerWord) / minutes;
        const double netWpm =
            (static_cast<double>(metrics.correctCharacters) / kCharactersPerWord) / minutes;

        metrics.rawWpm = std::isfinite(rawWpm) ? std::max(0.0, rawWpm) : 0.0;
        metrics.wpm = std::isfinite(netWpm) ? std::max(0.0, netWpm) : 0.0;
    } else {
        metrics.rawWpm = 0.0;
        metrics.wpm = 0.0;
    }

    return metrics;
}

TestResult ScoreCalculator::toTestResult(
    const Attempt& attempt,
    SessionMode mode,
    std::string contextId,
    Attempt::TimePoint now) {
    const ScoreMetrics metrics = evaluate(attempt, now);

    TestResult result;
    result.mode = mode;
    result.contextId = std::move(contextId);
    result.wpm = metrics.wpm;
    result.accuracy = metrics.accuracy;
    result.durationSeconds = metrics.durationSeconds;
    result.promptLength = metrics.promptLength;
    result.typedLength = metrics.typedLength;
    result.correctCharacters = metrics.correctCharacters;
    result.incorrectCharacters = metrics.incorrectCharacters;
    result.errorEvents = metrics.errorEvents;
    result.keyErrors = attempt.keyErrorSummaries();
    result.completedAt = std::chrono::system_clock::now();
    result.normalize();
    return result;
}

}  // namespace typing::domain
