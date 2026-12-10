#include "application/KeyErrorAnalyzer.h"

#include <cassert>
#include <chrono>
#include <string>
#include <vector>

using namespace std::chrono_literals;
using typing::application::KeyErrorAnalyzer;
using typing::application::KeyErrorAnalyzerConfig;
using typing::domain::KeyErrorSummary;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::domain::UserProfile;

namespace {

TestResult resultAt(std::chrono::system_clock::time_point time,
                    std::vector<KeyErrorSummary> keyErrors) {
    TestResult result;
    result.mode = SessionMode::Practice;
    result.completedAt = time;
    result.keyErrors = std::move(keyErrors);
    return result;
}

KeyErrorSummary summary(std::string key, std::size_t exposures,
                        std::size_t substitutions = 0, std::size_t misses = 0,
                        std::size_t corrected = 0) {
    return {std::move(key), exposures, substitutions, misses, corrected};
}

void testRanksNormalizedErrorsAndSkipsUnexposedKeys() {
    UserProfile profile;
    auto first = resultAt(std::chrono::system_clock::time_point(1s),
                          {summary("a", 10, 2, 0, 1), summary("b", 0, 0, 0),
                           summary("c", 10, 0, 0)});
    profile.addResult(std::move(first));

    const auto report = KeyErrorAnalyzer{}.analyze(profile, {.recentAttemptWindow = 5,
                                                              .minimumExposures = 1});
    assert(report.sufficientData);
    assert(report.attemptsAnalyzed == 1);
    assert(report.rankedWeakKeys.size() == 1);
    assert(report.rankedWeakKeys[0].expectedKey == "a");
    assert(report.rankedWeakKeys[0].errorCount == 2);
    assert(report.rankedWeakKeys[0].correctedMistakes == 1);
    assert(report.rankedWeakKeys[0].presentations == 10);
    assert(report.rankedWeakKeys[0].errorRate == 0.2);
    assert(report.rankedWeakKeys[0].reason.find("2 errors") != std::string::npos);
}

void testTiesFavorTheMoreRecentError() {
    UserProfile profile;
    profile.addResult(resultAt(std::chrono::system_clock::time_point(1s), {summary("a", 10, 1)}));
    profile.addResult(resultAt(std::chrono::system_clock::time_point(2s), {summary("b", 10, 1)}));

    KeyErrorAnalyzerConfig config;
    config.recentAttemptWindow = 2;
    config.minimumExposures = 1;
    const auto report = KeyErrorAnalyzer{}.analyze(profile, config);
    assert(report.rankedWeakKeys.size() == 2);
    assert(report.rankedWeakKeys[0].expectedKey == "b");
    assert(report.rankedWeakKeys[1].expectedKey == "a");
}

void testRecentWindowExcludesOlderAttempt() {
    UserProfile profile;
    profile.addResult(resultAt(std::chrono::system_clock::time_point(1s), {summary("a", 1, 1)}));
    profile.addResult(resultAt(std::chrono::system_clock::time_point(2s), {summary("b", 10, 1)}));

    KeyErrorAnalyzerConfig config;
    config.recentAttemptWindow = 1;
    config.minimumExposures = 1;
    const auto report = KeyErrorAnalyzer{}.analyze(profile, config);
    assert(report.attemptsAnalyzed == 1);
    assert(report.rankedWeakKeys.size() == 1);
    assert(report.rankedWeakKeys[0].expectedKey == "b");
}

void testMinimumExposureReportsInsufficientHistory() {
    UserProfile profile;
    profile.addResult(resultAt(std::chrono::system_clock::time_point(1s), {summary("a", 2, 1)}));

    KeyErrorAnalyzerConfig config;
    config.minimumExposures = 3;
    const auto report = KeyErrorAnalyzer{}.analyze(profile, config);
    assert(!report.sufficientData);
    assert(report.rankedWeakKeys.empty());
}

void testEmptyHistoryIsInsufficient() {
    const auto report = KeyErrorAnalyzer{}.analyze(UserProfile{});
    assert(!report.sufficientData);
    assert(report.attemptsAnalyzed == 0);
    assert(report.rankedWeakKeys.empty());
}

}  // namespace

int main() {
    testRanksNormalizedErrorsAndSkipsUnexposedKeys();
    testTiesFavorTheMoreRecentError();
    testRecentWindowExcludesOlderAttempt();
    testMinimumExposureReportsInsufficientHistory();
    testEmptyHistoryIsInsufficient();
    return 0;
}
