#pragma once

#include "application/KeySet.h"
#include "domain/SkillModel.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace typing::application {

/// The tuning of the assessment. Every value was checked against simulated typists (tests/application).
struct AssessmentConfig {
    /// Pretend presses that pull a target's error rates toward its baseline: the learner's average for a key, the last
    /// key's rate for a pair, the last pair's for a triple. Two slips in two presses is not proof of a weakness.
    double priorStrength = 20.0;
    /// Pretend presses behind a run's baseline (its last key or pair in every other context), pulling it toward that
    /// key or pair overall. Few: what the other contexts show should count quickly.
    double contextPriorStrength = 5.0;
    /// Weight of the upper-confidence bonus for keys: a key with little evidence is worth checking. Runs of letters
    /// get none: there are hundreds of them, so by luck some always look bad on little evidence.
    double exploration = 0.5;
    /// Presses a run of letters needs before it is ranked at all.
    std::size_t minimumRunExposures = 5;
    /// A run is ranked on its excess less this many standard errors: what its evidence can vouch for.
    double runCaution = 0.25;
    /// Pretend timed presses that pull a target's pause toward its baseline.
    double latencyPriorStrength = 5.0;
    /// Error-rate points one unit of log-slowness is worth (a key twice as slow as usual: 0.69 units).
    double slownessWeight = 0.12;
    /// Sessions after which unseen evidence counts half: stale targets come back for review.
    double staleSessions = 20.0;
    /// Mastery: at least this many presses, this many clean sessions in a row, and an error rate (with its
    /// uncertainty) no higher than this.
    std::size_t masteryExposures = 20;
    std::size_t masteryCleanSessions = 3;
    double masteryErrorRate = 0.08;
    /// A mastered target's priority is multiplied by this: still reviewed, rarely.
    double masteredWeight = 0.25;
};

/// A target is called weak when it adds at least this much to the error rate...
inline constexpr double kReportedExcess = 0.02;
/// ...and that excess is at least this many standard errors: credible, not luck.
inline constexpr double kWeakConfidence = 2.5;
/// A target is called slow when its pause is at least this many times its baseline...
inline constexpr double kReportedSlowness = 1.25;
/// ...over at least this much timed evidence.
inline constexpr double kSlowEvidence = 10.0;

/// How one target stands.
struct TargetAssessment {
    domain::SkillTargetKind kind = domain::SkillTargetKind::Key;
    std::string target;
    std::size_t exposures = 0;
    std::size_t corrected = 0;
    /// Estimated error rate now, after shrinkage.
    double errorRate = 0.0;
    double longTermRate = 0.0;
    /// What the target is compared with: the learner's average for a key, the last key (or pair) for a run.
    double baselineRate = 0.0;
    /// errorRate - baselineRate: the errors this target adds.
    double excess = 0.0;
    /// Pause relative to its baseline pause: 1 is usual, 2 twice as slow. 1 without timing.
    double slowness = 1.0;
    /// Standard error of errorRate.
    double standardError = 0.0;
    /// The upper-confidence bonus (keys only).
    double uncertainty = 0.0;
    double priority = 0.0;
    /// Credibly more error-prone than its baseline (see kReportedExcess, kWeakConfidence).
    bool weak = false;
    /// Credibly slower than its baseline (see kReportedSlowness, kSlowEvidence).
    bool slow = false;
    bool mastered = false;
};

struct SkillReport {
    /// Highest priority first; only targets the key set allows.
    std::vector<TargetAssessment> ranked;
    double averageErrorRate = 0.0;
    double typicalLatencyMs = 0.0;
    bool sufficientData = false;
};

[[nodiscard]] SkillReport assessSkills(const domain::SkillModel &model, const KeySet &allowed,
                                       const AssessmentConfig &config = {});

/// Up to `count` targets drawn without repeats from the strongest candidates, weighted toward the highest priority.
[[nodiscard]] std::vector<TargetAssessment> chooseFocus(const SkillReport &report, std::size_t count, std::mt19937 &rng);

}  // namespace typing::application
