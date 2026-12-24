#pragma once

#include "domain/CharacterStatus.h"
#include "domain/KeyErrorSummary.h"
#include "domain/TypingObservation.h"

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace typing::domain {

/// Lifecycle state of a typing attempt.
enum class AttemptState {
    NotStarted,  ///< Created, waiting for the first input or explicit start.
    InProgress,  ///< Started and accepting input/backspace.
    Paused,      ///< Started but temporarily not accepting input or counting time.
    Completed    ///< Finished (all prompt characters typed or ended early).
};

/// Framework-independent state of a single live typing attempt.
///
/// Invariants:
/// - Prompt is non-empty (empty prompts throw std::invalid_argument).
/// - Typed input length never exceeds prompt length; extra input is ignored.
/// - Timing starts at most once (on first input or explicit start) and freezes on completion.
/// - Unfinished attempts have isComplete() == false and no end timestamp.
/// - Backspace removes the last typed character while retaining total error_events.
class Attempt {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    /// Constructs an attempt from a non-empty UTF-8 prompt.
    /// Throws std::invalid_argument if the prompt is empty or contains no valid code points.
    explicit Attempt(std::string_view utf8Prompt);

    /// Explicitly starts the attempt timer if it has not started yet.
    /// Returns false if already started or completed.
    bool start(TimePoint now = Clock::now());

    /// Pauses an active attempt and freezes elapsed time until resume().
    bool pause(TimePoint now = Clock::now());

    /// Resumes a paused attempt without counting the paused interval.
    bool resume(TimePoint now = Clock::now());

    /// Applies one Unicode code point of typed input.
    /// Starts the attempt on first input, ignores input if completed or already at prompt length,
    /// and auto-completes when the final prompt character is typed.
    /// Returns true if the character was accepted.
    bool applyInput(char32_t codePoint, TimePoint now = Clock::now());

    /// Convenience overload accepting a UTF-8 string (applies each code point in order).
    /// Returns the number of code points accepted.
    std::size_t applyUtf8Input(std::string_view utf8Text, TimePoint now = Clock::now());

    /// Removes the last typed code point if InProgress and input is non-empty.
    /// Returns true if a character was removed.
    bool backspace(TimePoint now = Clock::now());

    /// Ends the attempt (for example, when the user stops early).
    /// Safe to call on an already completed attempt (no-op, returns false).
    bool finish(TimePoint now = Clock::now());

    [[nodiscard]] AttemptState state() const noexcept { return state_; }
    [[nodiscard]] bool isComplete() const noexcept { return state_ == AttemptState::Completed; }
    [[nodiscard]] bool isPromptFullyTyped() const noexcept { return input_.size() == prompt_.size(); }

    [[nodiscard]] std::size_t promptLength() const noexcept { return prompt_.size(); }
    [[nodiscard]] std::size_t typedLength() const noexcept { return input_.size(); }
    [[nodiscard]] std::size_t remainingLength() const noexcept { return prompt_.size() - input_.size(); }

    [[nodiscard]] std::string promptUtf8() const;
    [[nodiscard]] std::string typedUtf8() const;

    /// Per-character status aligned with prompt positions [0, promptLength()).
    [[nodiscard]] std::vector<CharacterStatus> statuses() const;

    [[nodiscard]] std::size_t correctCharacters() const noexcept;
    [[nodiscard]] std::size_t incorrectCharacters() const noexcept;
    [[nodiscard]] std::size_t errorEvents() const noexcept { return errorEvents_; }
    [[nodiscard]] std::size_t backspaceCount() const noexcept { return backspaceCount_; }
    /// Aggregates expected-key exposures, substitutions, misses, and corrected mistakes.
    [[nodiscard]] std::vector<KeyErrorSummary> keyErrorSummaries() const;
    /// What the attempt showed about each key, and each run of two and three letters, over the text reached so far.
    ///
    /// Rules: an error is a wrong first keystroke at a position, so a fixed mistake still counts (and is also counted as
    /// corrected). A run's error is a wrong first keystroke at its last letter while its earlier letters were right first
    /// time; a run whose earlier letters were wrong is not observed at all, so one slip is blamed on the run leading into
    /// it and not on the runs after it. Latency is the pause before a first keystroke that was right, measured from the
    /// keystroke before it (Backspace included); the first keystroke, the first after a pause, and pauses over
    /// kMaxTimedPauseMs (the learner looked away) are not timed.
    [[nodiscard]] AttemptObservations observations() const;

    static constexpr double kMaxTimedPauseMs = 3000.0;

    [[nodiscard]] std::optional<TimePoint> startTime() const noexcept { return startTime_; }
    [[nodiscard]] std::optional<TimePoint> endTime() const noexcept { return endTime_; }

    /// Elapsed duration in seconds (>= 0.0).
    /// Returns 0.0 if NotStarted; freezes at (endTime - startTime) once Completed.
    [[nodiscard]] double elapsedSeconds(TimePoint now = Clock::now()) const noexcept;

private:
    std::u32string prompt_;
    std::u32string input_;
    AttemptState state_ = AttemptState::NotStarted;
    std::optional<TimePoint> startTime_;
    std::optional<TimePoint> endTime_;
    std::optional<TimePoint> pauseStartTime_;
    Clock::duration pausedDuration_{};
    std::size_t errorEvents_ = 0;
    std::size_t backspaceCount_ = 0;
    std::vector<std::size_t> substitutionsByPosition_;
    std::vector<std::size_t> correctedByPosition_;
    std::vector<std::vector<TypedKeyErrorSummary>> typedSubstitutionsByPosition_;
    /// Per position: whether its first keystroke was right (1), wrong (-1) or not made yet (0).
    std::vector<signed char> firstTryByPosition_;
    /// Per position: the pause in milliseconds before a first keystroke that was right, or -1 when not timed.
    std::vector<double> latencyMsByPosition_;
    /// The last keystroke (typed or Backspace); empty before the first one and after a pause.
    std::optional<TimePoint> lastKeystrokeTime_;
};

}  // namespace typing::domain
