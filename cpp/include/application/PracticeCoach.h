#pragma once

#include "application/KeyboardLayout.h"
#include "application/SkillAssessor.h"
#include "domain/TypingObservation.h"
#include "domain/UserProfile.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace typing::application {

/// Why a drill works on one target, and how to work on it.
struct FocusInsight {
    /// As the learner reads it: k, comma, space, "ck".
    std::string target;
    /// The evidence, short enough for one line: "missed 54% of the time · you average 5%".
    std::string finding;
    /// The same in a few words, for a chip beside the target: "missed 54%", "2.4× pause", "review".
    std::string label;
    /// How to work on it, in one sentence, from where the key sits and what the learner types instead.
    std::string tip;
};

/// For each key, the key typed most often in its place over the recent saved results, when one stands out: at least
/// two slips, and more of them than any other key.
[[nodiscard]] std::map<std::string, std::string> commonSlips(const domain::UserProfile &profile,
                                                             std::size_t recentAttempts = 20);

/// One insight per focus target, in order.
[[nodiscard]] std::vector<FocusInsight> coachFocus(const std::vector<TargetAssessment> &focus, const SkillReport &report,
                                                   const std::map<std::string, std::string> &slips,
                                                   const KeyboardLayout &layout = KeyboardLayout::current());

/// How a focus target went in one drill against how it stood before ("k: missed 2 of 14 (14%), was 54%"), or ""
/// when the drill did not type it.
[[nodiscard]] std::string describeOutcome(const TargetAssessment &before, const domain::AttemptObservations &drill);

/// The same in a few words, for the target's chip: "54% → 14%", "2.4× → 1.3×"; empty when the drill did not type it.
[[nodiscard]] std::string outcomeLabel(const TargetAssessment &before, const domain::AttemptObservations &drill);

/// What stood out in one finished passage: the key missed most (two slips or more) and the key paused on longest
/// (half as long again as usual, over three timed presses or more), or "" when nothing did.
[[nodiscard]] std::string describeRun(const domain::AttemptObservations &run);

}  // namespace typing::application
