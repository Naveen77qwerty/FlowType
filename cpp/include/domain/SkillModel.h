#pragma once

#include "domain/KeyErrorSummary.h"
#include "domain/TypingObservation.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace typing::domain {

enum class SkillTargetKind { Key, Bigram, Trigram };

/// What FlowType has learned about one practice target: a key, or a run of two or three letters.
///
/// Evidence is kept twice, as exposures and first-try errors in which each older press counts a little less: "recent"
/// halves an old press's weight every kRecentHalfLife presses of this target, "long" every kLongHalfLife. The recent
/// pair follows the learner quickly, the long pair steadies it, and the gap between them is the trend. The lifetime
/// counts are never discounted.
struct TargetSkill {
    SkillTargetKind kind = SkillTargetKind::Key;
    std::string target;
    double recentExposures = 0.0;
    double recentErrors = 0.0;
    double longExposures = 0.0;
    double longErrors = 0.0;
    /// Mean pause before a press that was right first time, over recent timed presses (recent half-life).
    double latencyMs = 0.0;
    /// How much timed evidence latencyMs rests on, discounted like recentExposures.
    double timedWeight = 0.0;
    std::size_t exposures = 0;
    std::size_t errors = 0;
    std::size_t corrected = 0;
    /// Sessions in a row with enough presses and an error rate at or under kCleanErrorRate.
    std::size_t cleanSessions = 0;
    /// The session (counting from 1) this target last appeared in.
    std::size_t lastSession = 0;
};

/// A learner's typing skill per target, updated after every session and saved with their profile.
class SkillModel {
public:
    static constexpr double kRecentHalfLife = 45.0;
    static constexpr double kLongHalfLife = 200.0;
    static constexpr double kCleanErrorRate = 0.05;
    static constexpr std::size_t kCleanMinimumExposures = 3;
    /// Most targets kept. Past it the pairs and triples with the least long-term evidence are dropped; keys never are.
    static constexpr std::size_t kCapacity = 600;

    /// Adds one session's observations.
    void record(const AttemptObservations &observations);

    /// Adds one saved result from before this model existed: per-key counts, no timing, no runs of letters.
    void recordKeyErrors(const std::vector<KeyErrorSummary> &keyErrors);

    [[nodiscard]] const TargetSkill *find(SkillTargetKind kind, std::string_view target) const;
    [[nodiscard]] const std::vector<TargetSkill> &targets() const noexcept { return targets_; }
    [[nodiscard]] std::size_t sessions() const noexcept { return sessions_; }
    [[nodiscard]] bool empty() const noexcept { return targets_.empty(); }

    /// A model as it was saved.
    [[nodiscard]] static SkillModel restore(std::vector<TargetSkill> targets, std::size_t sessions);

private:
    TargetSkill &target(SkillTargetKind kind, const std::string &name);
    void add(SkillTargetKind kind, const TargetObservation &seen);
    void trim();

    std::vector<TargetSkill> targets_;
    std::size_t sessions_ = 0;
};

}  // namespace typing::domain
