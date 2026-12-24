#include "domain/SkillModel.h"

#include <algorithm>
#include <cmath>

namespace typing::domain {

namespace {

/// How much an old press still weighs after `presses` newer ones, for evidence that halves every `halfLife` presses.
double decay(double presses, double halfLife) {
    return std::exp2(-presses / halfLife);
}

}  // namespace

TargetSkill &SkillModel::target(SkillTargetKind kind, const std::string &name) {
    const auto found = std::find_if(targets_.begin(), targets_.end(), [&](const TargetSkill &skill) {
        return skill.kind == kind && skill.target == name;
    });
    if (found != targets_.end()) {
        return *found;
    }
    TargetSkill &added = targets_.emplace_back();
    added.kind = kind;
    added.target = name;
    return added;
}

void SkillModel::add(SkillTargetKind kind, const TargetObservation &seen) {
    if (seen.target.empty() || seen.exposures == 0) {
        return;
    }
    TargetSkill &skill = target(kind, seen.target);
    const double presses = static_cast<double>(seen.exposures);
    const double errors = static_cast<double>(std::min(seen.errors, seen.exposures));

    const double recent = decay(presses, kRecentHalfLife);
    skill.recentExposures = skill.recentExposures * recent + presses;
    skill.recentErrors = skill.recentErrors * recent + errors;
    const double longTerm = decay(presses, kLongHalfLife);
    skill.longExposures = skill.longExposures * longTerm + presses;
    skill.longErrors = skill.longErrors * longTerm + errors;

    if (seen.timed > 0) {
        const double timed = static_cast<double>(seen.timed);
        const double kept = skill.timedWeight * decay(timed, kRecentHalfLife);
        skill.latencyMs = (skill.latencyMs * kept + seen.totalLatencyMs) / (kept + timed);
        skill.timedWeight = kept + timed;
    }

    skill.exposures += seen.exposures;
    skill.errors += std::min(seen.errors, seen.exposures);
    skill.corrected += std::min(seen.corrected, seen.errors);
    if (errors > kCleanErrorRate * presses) {
        skill.cleanSessions = 0;
    } else if (seen.exposures >= kCleanMinimumExposures) {
        ++skill.cleanSessions;
    }
    skill.lastSession = sessions_;
}

void SkillModel::record(const AttemptObservations &observations) {
    ++sessions_;
    for (const TargetObservation &seen : observations.keys) {
        add(SkillTargetKind::Key, seen);
    }
    for (const TargetObservation &seen : observations.bigrams) {
        add(SkillTargetKind::Bigram, seen);
    }
    for (const TargetObservation &seen : observations.trigrams) {
        add(SkillTargetKind::Trigram, seen);
    }
    trim();
}

void SkillModel::recordKeyErrors(const std::vector<KeyErrorSummary> &keyErrors) {
    ++sessions_;
    for (const KeyErrorSummary &key : keyErrors) {
        const std::size_t errors = std::min(key.exposures, key.substitutions + key.misses);
        add(SkillTargetKind::Key, {key.expectedKey, key.exposures, errors, std::min(key.correctedMistakes, errors)});
    }
    trim();
}

void SkillModel::trim() {
    if (targets_.size() <= kCapacity) {
        return;
    }
    // Keys first, then runs with the most long-term evidence, the most recently seen breaking ties.
    std::stable_sort(targets_.begin(), targets_.end(), [](const TargetSkill &left, const TargetSkill &right) {
        const bool leftKey = left.kind == SkillTargetKind::Key;
        const bool rightKey = right.kind == SkillTargetKind::Key;
        if (leftKey != rightKey) {
            return leftKey;
        }
        if (left.longExposures != right.longExposures) {
            return left.longExposures > right.longExposures;
        }
        return left.lastSession > right.lastSession;
    });
    targets_.resize(kCapacity);
}

const TargetSkill *SkillModel::find(SkillTargetKind kind, std::string_view target) const {
    const auto found = std::find_if(targets_.begin(), targets_.end(), [&](const TargetSkill &skill) {
        return skill.kind == kind && skill.target == target;
    });
    return found == targets_.end() ? nullptr : &*found;
}

SkillModel SkillModel::restore(std::vector<TargetSkill> targets, std::size_t sessions) {
    SkillModel model;
    model.targets_ = std::move(targets);
    model.sessions_ = sessions;
    model.trim();
    return model;
}

}  // namespace typing::domain
