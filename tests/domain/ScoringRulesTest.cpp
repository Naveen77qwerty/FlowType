#include "domain/Attempt.h"
#include "domain/ScoreCalculator.h"

#include <cassert>
#include <algorithm>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;
using typing::domain::Attempt;
using typing::domain::ScoreCalculator;
using typing::domain::ScoreMetrics;
using typing::domain::SessionMode;

namespace {

bool approxEqual(double a, double b, double eps = 1e-6) {
    return std::abs(a - b) <= eps;
}

void testPerfectAttempt() {
    // 25 characters = 5 standard words. Typed in 10 seconds => 30.0 WPM.
    const auto t0 = Attempt::Clock::now();
    const auto tEnd = t0 + 10s;
    Attempt attempt("abcdefghijklmnopqrstuvwxy");

    assert(attempt.applyUtf8Input("abcdefghijklmnopqrstuvwx", t0) == 24);
    assert(attempt.applyInput(U'y', tEnd));
    assert(attempt.isComplete());

    const ScoreMetrics m = ScoreCalculator::evaluate(attempt, tEnd + 5s);
    assert(approxEqual(m.durationSeconds, 10.0));
    assert(approxEqual(m.wpm, 30.0));
    assert(approxEqual(m.rawWpm, 30.0));
    assert(approxEqual(m.accuracy, 100.0));
    assert(m.promptLength == 25);
    assert(m.typedLength == 25);
    assert(m.correctCharacters == 25);
    assert(m.incorrectCharacters == 0);
    assert(m.missedCharacters == 0);
    assert(m.errorEvents == 0);
    assert(m.correctedCharacters == 0);
}

void testPartialAndLiveVsFinalConsistency() {
    const auto t0 = Attempt::Clock::now();
    const auto tLive = t0 + 6s;
    Attempt attempt("0123456789");  // 10 chars

    // Type 5 chars (4 correct, 1 wrong) in 6s (0.1 min):
    // rawWpm = (5/5)/0.1 = 10.0; netWpm = (4/5)/0.1 = 8.0; accuracy = 80.0%
    assert(attempt.applyUtf8Input("0123X", t0) == 5);
    assert(!attempt.isComplete());

    const ScoreMetrics live = ScoreCalculator::evaluate(attempt, tLive);
    assert(approxEqual(live.durationSeconds, 6.0));
    assert(approxEqual(live.rawWpm, 10.0));
    assert(approxEqual(live.wpm, 8.0));
    assert(approxEqual(live.accuracy, 80.0));
    assert(live.missedCharacters == 5);

    // Finish at the exact same timestamp: final score must match live score.
    assert(attempt.finish(tLive));
    const ScoreMetrics finalMetrics = ScoreCalculator::evaluate(attempt, tLive + 20s);
    assert(approxEqual(finalMetrics.wpm, live.wpm));
    assert(approxEqual(finalMetrics.rawWpm, live.rawWpm));
    assert(approxEqual(finalMetrics.accuracy, live.accuracy));
    assert(approxEqual(finalMetrics.durationSeconds, live.durationSeconds));
    assert(finalMetrics.missedCharacters == live.missedCharacters);

    const auto result = ScoreCalculator::toTestResult(
        attempt, SessionMode::Practice, "prompt-1", tLive + 20s);
    assert(approxEqual(result.wpm, finalMetrics.wpm));
    assert(approxEqual(result.accuracy, finalMetrics.accuracy));
    assert(result.mode == SessionMode::Practice);
    assert(result.contextId == "prompt-1");
}

void testAllWrongAttempt() {
    const auto t0 = Attempt::Clock::now();
    const auto tEnd = t0 + 12s;  // 0.2 min
    Attempt attempt("abcde");    // 5 chars = 1 word

    assert(attempt.applyUtf8Input("zzzz", t0) == 4);
    assert(attempt.applyInput(U'z', tEnd));
    assert(attempt.isComplete());

    const ScoreMetrics m = ScoreCalculator::evaluate(attempt, tEnd);
    assert(approxEqual(m.wpm, 0.0));
    assert(approxEqual(m.rawWpm, 5.0));
    assert(approxEqual(m.accuracy, 0.0));
    assert(m.correctCharacters == 0);
    assert(m.incorrectCharacters == 5);
    assert(m.missedCharacters == 0);
    assert(m.errorEvents == 5);
    assert(m.correctedCharacters == 0);
}

void testMissingCharactersOnEarlyFinish() {
    const auto t0 = Attempt::Clock::now();
    const auto tEnd = t0 + 6s;  // 0.1 min
    Attempt attempt("abcdefghij");

    assert(attempt.applyUtf8Input("abcde", t0) == 5);
    assert(attempt.finish(tEnd));

    const ScoreMetrics m = ScoreCalculator::evaluate(attempt, tEnd);
    assert(m.promptLength == 10);
    assert(m.typedLength == 5);
    assert(m.correctCharacters == 5);
    assert(m.incorrectCharacters == 0);
    assert(m.missedCharacters == 5);
    assert(approxEqual(m.accuracy, 100.0));
    assert(approxEqual(m.wpm, 10.0));
}

void testExtraInputIgnored() {
    const auto t0 = Attempt::Clock::now();
    const auto tEnd = t0 + 6s;  // 0.1 min
    Attempt attempt("hello");

    assert(attempt.applyUtf8Input("hell", t0) == 4);
    assert(attempt.applyInput(U'o', tEnd));
    assert(!attempt.applyInput(U'!', tEnd + 1s));  // Extra char ignored.

    const ScoreMetrics m = ScoreCalculator::evaluate(attempt, tEnd + 1s);
    assert(m.promptLength == 5);
    assert(m.typedLength == 5);
    assert(m.correctCharacters == 5);
    assert(m.incorrectCharacters == 0);
    assert(m.missedCharacters == 0);
    assert(approxEqual(m.wpm, 10.0));
    assert(approxEqual(m.rawWpm, 10.0));
    assert(approxEqual(m.accuracy, 100.0));
}

void testCorrectedCharacters() {
    const auto t0 = Attempt::Clock::now();
    const auto tEnd = t0 + 6s;
    Attempt attempt("cat");

    assert(attempt.applyInput(U'c', t0));
    assert(attempt.applyInput(U'x', t0 + 1s));  // Error event #1
    assert(attempt.backspace());                // Corrected
    assert(attempt.applyInput(U'a', t0 + 2s));
    assert(attempt.applyInput(U't', tEnd));
    assert(attempt.isComplete());

    const ScoreMetrics m = ScoreCalculator::evaluate(attempt, tEnd);
    assert(m.correctCharacters == 3);
    assert(m.incorrectCharacters == 0);
    assert(m.errorEvents == 1);
    assert(m.correctedCharacters == 1);
    assert(approxEqual(m.accuracy, 100.0));
    assert(approxEqual(m.wpm, 6.0));  // (3/5) / 0.1 = 6.0

    const auto result = ScoreCalculator::toTestResult(attempt);
    assert(result.keyErrors.size() == 3);
    const auto keyA = std::find_if(result.keyErrors.begin(), result.keyErrors.end(),
                                   [](const auto& key) { return key.expectedKey == "a"; });
    assert(keyA != result.keyErrors.end());
    assert(keyA->exposures == 1);
    assert(keyA->substitutions == 1);
    assert(keyA->correctedMistakes == 1);
    assert(keyA->misses == 0);
    assert(keyA->typedKeySubstitutions.size() == 1);
    assert(keyA->typedKeySubstitutions.front().typedKey == "x");
    assert(keyA->typedKeySubstitutions.front().substitutions == 1);
    assert(keyA->typedKeySubstitutions.front().correctedMistakes == 1);
}

void testKeyErrorsCountMissesAndNormalizeSpace() {
    Attempt attempt("a b");
    assert(attempt.applyInput(U'a'));
    assert(attempt.finish());

    const auto result = ScoreCalculator::toTestResult(attempt);
    const auto space = std::find_if(result.keyErrors.begin(), result.keyErrors.end(),
                                    [](const auto& key) { return key.expectedKey == "space"; });
    const auto missingB = std::find_if(result.keyErrors.begin(), result.keyErrors.end(),
                                       [](const auto& key) { return key.expectedKey == "b"; });
    assert(space != result.keyErrors.end() && space->exposures == 1 && space->misses == 1);
    assert(missingB != result.keyErrors.end() && missingB->exposures == 1 && missingB->misses == 1);
}

void testEmptyZeroAndNearZeroDuration() {
    const auto t0 = Attempt::Clock::now();

    // Empty unstarted attempt.
    Attempt emptyAttempt("hello");
    const ScoreMetrics emptyMetrics = ScoreCalculator::evaluate(emptyAttempt, t0);
    assert(std::isfinite(emptyMetrics.wpm) && emptyMetrics.wpm == 0.0);
    assert(std::isfinite(emptyMetrics.rawWpm) && emptyMetrics.rawWpm == 0.0);
    assert(std::isfinite(emptyMetrics.accuracy) && emptyMetrics.accuracy == 0.0);
    assert(emptyMetrics.durationSeconds == 0.0);
    assert(emptyMetrics.missedCharacters == 5);

    // Zero-duration completed attempt.
    Attempt zeroDuration("hi");
    assert(zeroDuration.applyUtf8Input("hi", t0) == 2);
    assert(zeroDuration.isComplete());
    const ScoreMetrics zeroMetrics = ScoreCalculator::evaluate(zeroDuration, t0);
    assert(std::isfinite(zeroMetrics.wpm) && zeroMetrics.wpm == 0.0);
    assert(std::isfinite(zeroMetrics.rawWpm) && zeroMetrics.rawWpm == 0.0);
    assert(approxEqual(zeroMetrics.accuracy, 100.0));

    // Near-zero duration (1ms < kMinScoringDurationSeconds): must not blow up WPM.
    Attempt nearZero("hi");
    assert(nearZero.applyInput(U'h', t0));
    assert(nearZero.applyInput(U'i', t0 + 1ms));
    const ScoreMetrics nearZeroMetrics = ScoreCalculator::evaluate(nearZero, t0 + 1ms);
    assert(std::isfinite(nearZeroMetrics.wpm) && nearZeroMetrics.wpm == 0.0);
    assert(std::isfinite(nearZeroMetrics.rawWpm) && nearZeroMetrics.rawWpm == 0.0);
    assert(approxEqual(nearZeroMetrics.accuracy, 100.0));
}

}  // namespace

int main() {
    testPerfectAttempt();
    testPartialAndLiveVsFinalConsistency();
    testAllWrongAttempt();
    testMissingCharactersOnEarlyFinish();
    testExtraInputIgnored();
    testCorrectedCharacters();
    testKeyErrorsCountMissesAndNormalizeSpace();
    testEmptyZeroAndNearZeroDuration();
    return 0;
}
