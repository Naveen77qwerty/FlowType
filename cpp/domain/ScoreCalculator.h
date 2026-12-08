#pragma once

#include "domain/Attempt.h"
#include "domain/CharacterStatus.h"
#include "domain/TestResult.h"

#include <cstddef>
#include <string>

namespace typing::domain {

/// Snapshot of typing metrics derived from an Attempt using one shared rule
/// for both live updates and finalized results.
///
/// Semantics:
/// - correctCharacters: currently matching code points in [0, typedLength).
/// - incorrectCharacters: currently mismatching code points in [0, typedLength).
/// - missedCharacters: untyped trailing code points (promptLength - typedLength).
/// - errorEvents: total mismatching keystrokes ever entered (retained across backspace).
/// - correctedCharacters: error events subsequently fixed via backspace
///   (errorEvents - incorrectCharacters, clamped >= 0).
/// - rawWpm: (typedLength / 5.0) / minutes, 0.0 when duration < kMinScoringDurationSeconds.
/// - wpm: (correctCharacters / 5.0) / minutes, 0.0 when duration < kMinScoringDurationSeconds.
/// - accuracy: 100.0 * correctCharacters / typedLength in [0.0, 100.0], or 0.0 if untyped.
struct ScoreMetrics {
    double wpm = 0.0;
    double rawWpm = 0.0;
    double accuracy = 0.0;
    double durationSeconds = 0.0;

    std::size_t promptLength = 0;
    std::size_t typedLength = 0;
    std::size_t correctCharacters = 0;
    std::size_t incorrectCharacters = 0;
    std::size_t missedCharacters = 0;
    std::size_t errorEvents = 0;
    std::size_t correctedCharacters = 0;
};

/// Framework-independent scoring calculator for live and completed attempts.
class ScoreCalculator {
public:
    static constexpr double kCharactersPerWord = 5.0;
    static constexpr double kMinScoringDurationSeconds = 0.05;

    /// Evaluates current or completed metrics for an Attempt at the given monotonic time.
    /// Live and final scores use this exact same rule.
    [[nodiscard]] static ScoreMetrics evaluate(
        const Attempt& attempt,
        Attempt::TimePoint now = Attempt::Clock::now()) noexcept;

    /// Converts an Attempt snapshot into a normalized TestResult using evaluate().
    [[nodiscard]] static TestResult toTestResult(
        const Attempt& attempt,
        SessionMode mode = SessionMode::Practice,
        std::string contextId = {},
        Attempt::TimePoint now = Attempt::Clock::now());
};

}  // namespace typing::domain
