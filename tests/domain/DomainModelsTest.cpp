#include "domain/Attempt.h"
#include "domain/CharacterStatus.h"
#include "domain/TestResult.h"
#include "domain/UserProfile.h"

#include <cassert>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <string>

using namespace std::chrono_literals;
using typing::domain::Attempt;
using typing::domain::AttemptState;
using typing::domain::CharacterStatus;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::domain::UserProfile;

namespace {

void testEmptyPromptRejected() {
    bool threw = false;
    try {
        Attempt empty("");
        (void)empty;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

void testInitialUnstartedState() {
    const auto t0 = Attempt::Clock::now();
    Attempt attempt("abc");

    assert(attempt.state() == AttemptState::NotStarted);
    assert(!attempt.isComplete());
    assert(!attempt.isPromptFullyTyped());
    assert(attempt.promptLength() == 3);
    assert(attempt.typedLength() == 0);
    assert(attempt.remainingLength() == 3);
    assert(!attempt.startTime().has_value());
    assert(!attempt.endTime().has_value());
    assert(attempt.elapsedSeconds(t0) == 0.0);

    const auto statuses = attempt.statuses();
    assert(statuses.size() == 3);
    assert(statuses[0] == CharacterStatus::Current);
    assert(statuses[1] == CharacterStatus::Pending);
    assert(statuses[2] == CharacterStatus::Pending);
}

void testInputLongerThanPromptIgnoredAndAutoCompletes() {
    const auto t0 = Attempt::Clock::now();
    const auto t1 = t0 + 2s;
    const auto t2 = t0 + 5s;

    Attempt attempt("hi");
    assert(attempt.applyInput(U'h', t0));
    assert(attempt.state() == AttemptState::InProgress);
    assert(!attempt.isComplete());
    assert(attempt.elapsedSeconds(t1) >= 1.9);

    assert(attempt.applyInput(U'i', t1));
    assert(attempt.state() == AttemptState::Completed);
    assert(attempt.isComplete());
    assert(attempt.isPromptFullyTyped());
    assert(attempt.typedLength() == 2);
    assert(attempt.remainingLength() == 0);

    // Extra input beyond prompt length is rejected and does not alter state or elapsed time.
    assert(!attempt.applyInput(U'!', t2));
    assert(attempt.typedUtf8() == "hi");
    assert(std::abs(attempt.elapsedSeconds(t2) - 2.0) < 1e-6);

    // Backspace after completion is also rejected.
    assert(!attempt.backspace());
}

void testBackspaceAndErrorEventRetention() {
    const auto t0 = Attempt::Clock::now();
    Attempt attempt("cat");

    assert(attempt.applyInput(U'c', t0));
    assert(attempt.applyInput(U'x', t0 + 1s));  // Wrong character.
    assert(attempt.incorrectCharacters() == 1);
    assert(attempt.errorEvents() == 1);

    auto statuses = attempt.statuses();
    assert(statuses[0] == CharacterStatus::Correct);
    assert(statuses[1] == CharacterStatus::Incorrect);
    assert(statuses[2] == CharacterStatus::Current);

    assert(attempt.backspace());
    assert(attempt.backspaceCount() == 1);
    assert(attempt.typedLength() == 1);
    assert(attempt.incorrectCharacters() == 0);
    // Total error events remain retained after backspace correction.
    assert(attempt.errorEvents() == 1);

    assert(attempt.applyInput(U'a', t0 + 2s));
    assert(attempt.applyInput(U't', t0 + 3s));
    assert(attempt.isComplete());
    assert(attempt.correctCharacters() == 3);
    assert(attempt.incorrectCharacters() == 0);
    assert(attempt.errorEvents() == 1);
}

void testPauseFreezesAttemptDurationAndInput() {
    const auto t0 = Attempt::Clock::now();
    Attempt attempt("ab");

    assert(attempt.applyInput(U'a', t0));
    assert(attempt.pause(t0 + 2s));
    assert(attempt.state() == AttemptState::Paused);
    assert(std::abs(attempt.elapsedSeconds(t0 + 9s) - 2.0) < 1e-6);
    assert(!attempt.applyInput(U'b', t0 + 9s));
    assert(attempt.typedLength() == 1);

    assert(attempt.resume(t0 + 10s));
    assert(attempt.state() == AttemptState::InProgress);
    assert(std::abs(attempt.elapsedSeconds(t0 + 12s) - 4.0) < 1e-6);
    assert(attempt.applyInput(U'b', t0 + 13s));
    assert(attempt.state() == AttemptState::Completed);
    assert(std::abs(attempt.elapsedSeconds(t0 + 20s) - 5.0) < 1e-6);
}

void testUnfinishedAttemptStoppedEarly() {
    const auto t0 = Attempt::Clock::now();
    const auto t1 = t0 + 4s;

    Attempt attempt("hello");
    assert(attempt.applyUtf8Input("he", t0) == 2);
    assert(!attempt.isComplete());
    assert(!attempt.isPromptFullyTyped());

    assert(attempt.finish(t1));
    assert(attempt.isComplete());
    assert(!attempt.isPromptFullyTyped());
    assert(attempt.typedLength() == 2);
    assert(std::abs(attempt.elapsedSeconds(t1 + 10s) - 4.0) < 1e-6);

    // Second finish call is a no-op.
    assert(!attempt.finish(t1 + 5s));
    // Input after early finish is rejected.
    assert(!attempt.applyInput(U'l', t1 + 5s));

    // Completed attempt marks untyped characters as Pending (no Current cursor).
    const auto statuses = attempt.statuses();
    assert(statuses[0] == CharacterStatus::Correct);
    assert(statuses[1] == CharacterStatus::Correct);
    assert(statuses[2] == CharacterStatus::Pending);
}

void testUtf8CodePointLength() {
    const auto t0 = Attempt::Clock::now();
    Attempt attempt("aéb");  // 'é' is 2 bytes in UTF-8, 1 code point.
    assert(attempt.promptLength() == 3);

    assert(attempt.applyUtf8Input("aéb!", t0) == 3);
    assert(attempt.isComplete());
    assert(attempt.correctCharacters() == 3);
    assert(attempt.typedUtf8() == "aéb");
}

void testResultAndUserProfileInvariants() {
    UserProfile emptyProfile("");
    assert(emptyProfile.displayName() == "Learner");
    assert(emptyProfile.totalAttempts() == 0);
    assert(emptyProfile.averageWpm() == 0.0);
    assert(emptyProfile.averageAccuracy() == 0.0);
    assert(emptyProfile.bestWpm() == 0.0);

    TestResult outOfBounds;
    outOfBounds.mode = SessionMode::Practice;
    outOfBounds.contextId = "p-1";
    outOfBounds.wpm = -15.0;
    outOfBounds.accuracy = 140.0;
    outOfBounds.durationSeconds = -3.0;
    outOfBounds.promptLength = 5;
    outOfBounds.typedLength = 10;
    outOfBounds.correctCharacters = 8;
    outOfBounds.incorrectCharacters = 4;

    emptyProfile.addResult(outOfBounds);
    assert(emptyProfile.totalAttempts() == 1);
    const auto& stored = emptyProfile.history().front();
    assert(stored.wpm == 0.0);
    assert(stored.accuracy == 100.0);
    assert(stored.durationSeconds == 0.0);
    assert(stored.typedLength == 5);
    assert(stored.correctCharacters == 5);
    assert(stored.incorrectCharacters == 0);

    TestResult valid;
    valid.mode = SessionMode::Teaching;
    valid.contextId = "lesson-1";
    valid.wpm = 60.0;
    valid.accuracy = 90.0;
    valid.durationSeconds = 10.0;
    valid.promptLength = 10;
    valid.typedLength = 10;
    valid.correctCharacters = 9;
    valid.incorrectCharacters = 1;
    emptyProfile.addResult(valid);

    assert(emptyProfile.totalAttempts() == 2);
    assert(std::abs(emptyProfile.averageWpm() - 30.0) < 1e-9);
    assert(std::abs(emptyProfile.averageAccuracy() - 95.0) < 1e-9);
    assert(std::abs(emptyProfile.bestWpm() - 60.0) < 1e-9);
}

void testLessonProgressKeepsBestAndLatestAccuracyAcrossRetakes() {
    UserProfile profile("Learner");
    const auto firstCompleted = std::chrono::system_clock::time_point(1s);
    const auto latestCompleted = std::chrono::system_clock::time_point(2s);

    profile.recordLessonCompletion("home-row", 95.0, firstCompleted);
    profile.recordLessonCompletion("home-row", 88.0, latestCompleted);

    const auto *progress = profile.lessonProgressFor("home-row");
    assert(progress != nullptr);
    assert(progress->completed);
    assert(progress->attempts == 2);
    assert(std::abs(progress->bestAccuracy - 95.0) < 1e-6);
    assert(std::abs(progress->latestAccuracy - 88.0) < 1e-6);
    assert(progress->lastAttemptAt == latestCompleted);
    assert(profile.lessonProgress().size() == 1);
}

}  // namespace

int main() {
    testEmptyPromptRejected();
    testInitialUnstartedState();
    testInputLongerThanPromptIgnoredAndAutoCompletes();
    testBackspaceAndErrorEventRetention();
    testPauseFreezesAttemptDurationAndInput();
    testUnfinishedAttemptStoppedEarly();
    testUtf8CodePointLength();
    testResultAndUserProfileInvariants();
    testLessonProgressKeepsBestAndLatestAccuracyAcrossRetakes();
    return 0;
}
