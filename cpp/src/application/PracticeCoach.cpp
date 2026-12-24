#include "application/PracticeCoach.h"

#include "application/Utf8.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <utility>

namespace typing::application {

namespace {

using domain::SkillTargetKind;

/// Longest tip; a note about corrections is added only when it still fits.
constexpr std::size_t kLongestTip = 150;

std::string percent(double rate) { return std::to_string(static_cast<int>(std::lround(rate * 100.0))) + "%"; }

std::string ratio(double value) {
    char text[16];
    std::snprintf(text, sizeof text, "%.1f\xC3\x97", value);  // "2.4×"
    return text;
}

/// A key as the learner reads it.
std::string keyName(const std::string &key) {
    if (key == ",") return "comma";
    if (key == ".") return "full stop";
    if (key == ";") return "semicolon";
    if (key == "'") return "apostrophe";
    if (key == "/") return "slash";
    if (key == "\n") return "enter";
    if (key == "\t") return "tab";
    if (key == " ") return "space";
    return key;
}

std::string quoted(const std::string &run) { return "\"" + run + "\""; }

std::string targetName(const TargetAssessment &target) {
    return target.kind == SkillTargetKind::Key ? keyName(target.target) : quoted(target.target);
}

const KeyInfo *keyInfo(const std::string &key, const KeyboardLayout &layout) {
    if (key == "space") {
        return layout.find(U' ');
    }
    const std::u32string codePoints = fromUtf8(key);
    return codePoints.size() == 1 ? layout.find(codePoints.front()) : nullptr;
}

/// The key's place in its row, counting from the left.
int column(const KeyInfo &key, const KeyboardLayout &layout) {
    int place = 0;
    for (const KeyInfo &other : layout.keys()) {
        if (&other == &key) {
            return place;
        }
        if (other.row == key.row) {
            ++place;
        }
    }
    return place;
}

std::string handName(const KeyInfo &key) { return key.hand == Hand::Left ? "left" : "right"; }

/// "your right middle finger", "your left pinky", "your thumb".
std::string fingerPhrase(const KeyInfo &key) {
    if (key.finger == Finger::Thumb || key.hand == Hand::Either) {
        return "your thumb";
    }
    const char *finger = key.finger == Finger::Pinky    ? "pinky"
                         : key.finger == Finger::Ring   ? "ring finger"
                         : key.finger == Finger::Middle ? "middle finger"
                                                        : "index finger";
    return "your " + handName(key) + " " + finger;
}

/// The finding in a few words: the one number that made the target a focus.
std::string label(const TargetAssessment &target) {
    if (target.weak) {
        return (target.kind == SkillTargetKind::Key ? "missed " : "slips ") + percent(target.errorRate);
    }
    if (target.slow) {
        return ratio(target.slowness) + " pause";
    }
    return target.mastered ? "review" : "a check";
}

std::string finding(const TargetAssessment &target, const SkillReport &report) {
    std::string text;
    if (target.weak) {
        if (target.kind == SkillTargetKind::Key) {
            text = "missed " + percent(target.errorRate) + " of the time \xC2\xB7 you average " +
                   percent(report.averageErrorRate);
        } else {
            const std::string step = target.target.substr(target.target.size() - (target.kind == SkillTargetKind::Bigram ? 1 : 2));
            text = "slips " + percent(target.errorRate) + " \xC2\xB7 more than " +
                   (target.kind == SkillTargetKind::Bigram ? keyName(step) : quoted(step)) + " alone";
        }
        if (target.slow) {
            text += " \xC2\xB7 " + ratio(target.slowness) + " slower";
        }
        return text;
    }
    if (target.slow) {
        return "you pause " + ratio(target.slowness) + " longer before it";
    }
    if (target.mastered) {
        return "you know this one \xC2\xB7 a quick review";
    }
    if (target.excess >= kReportedExcess || target.slowness >= kReportedSlowness) {
        return "may be tricky for you \xC2\xB7 this drill checks";
    }
    return "not much to go on yet \xC2\xB7 this drill checks";
}

std::string keyTip(const TargetAssessment &target, const std::map<std::string, std::string> &slips,
                   const KeyboardLayout &layout) {
    const KeyInfo *key = keyInfo(target.target, layout);
    const std::string name = keyName(target.target == "space" ? " " : target.target);
    if (!key) {
        return "Type " + name + " slowly and surely: accuracy first, speed follows.";
    }
    if (key->finger == Finger::Thumb) {
        return "Tap space with your thumb and keep your fingers resting on the home row.";
    }
    const std::string finger = fingerPhrase(*key);
    if (target.slow && !target.weak) {
        return "Keep your eyes on the text and let " + finger + " find " + name + " by feel: an even pace beats a rush.";
    }
    const auto slip = slips.find(target.target);
    const KeyInfo *typed = slip != slips.end() ? keyInfo(slip->second, layout) : nullptr;
    if (typed) {
        const std::string instead = "You often hit " + keyName(slip->second == "space" ? " " : slip->second) + " instead";
        if (typed->hand == key->hand && typed->finger == key->finger && typed->row != key->row) {
            return instead + ", with the same finger: reach " + (key->row < typed->row ? "up" : "down") + " to " + name +
                   " and come back to the home row.";
        }
        if (typed->row == key->row && std::abs(column(*typed, layout) - column(*key, layout)) == 1) {
            return instead + ", the key to its " + (column(*typed, layout) < column(*key, layout) ? "left" : "right") +
                   ". Press " + name + " with " + finger + " and keep each finger on its own key.";
        }
        if (typed->hand != key->hand && typed->finger == key->finger && typed->row == key->row) {
            return instead + ", its twin on the other hand: " + name + " belongs to " + finger + ".";
        }
        return instead + ": say " + name + " in your head and press it with " + finger + ".";
    }
    switch (key->row) {
        case 0: return name + " is two rows up, typed by " + finger + ": keep your palm still and stretch just the finger.";
        case 1: return name + " is a reach up from the home row with " + finger + ": stretch, press and come straight back.";
        case 3:
            return name + " is a reach down from the home row with " + finger +
                   ": curl the finger, press and come straight back.";
        default:
            return name + " sits under " + finger + " on the home row: rest your fingers there and slow down a touch on it.";
    }
}

/// A run is coached on its last step, the move from its second-last letter to its last.
std::string runTip(const TargetAssessment &target, const KeyboardLayout &layout) {
    const std::u32string letters = fromUtf8(target.target);
    if (letters.size() < 2) {
        return "Type " + quoted(target.target) + " slowly as one unit, then speed up once it flows.";
    }
    const std::string from = toUtf8(letters[letters.size() - 2]);
    const std::string to = toUtf8(letters.back());
    const KeyInfo *first = layout.find(letters[letters.size() - 2]);
    const KeyInfo *second = layout.find(letters.back());
    if (!first || !second) {
        return "Type " + quoted(target.target) + " slowly as one unit, then speed up once it flows.";
    }
    if (from == to) {
        return "A double letter: tap " + to + " twice with a quick, even bounce.";
    }
    if (first->hand == second->hand && first->finger == second->finger) {
        return from + " and " + to + " both use " + fingerPhrase(*first) +
               ", so it has to jump: let it travel before you press.";
    }
    if (first->hand == second->hand) {
        return from + " and " + to + " are both on your " + handName(*first) + " hand: practise " + quoted(from + to) +
               " slowly until it rolls as one move.";
    }
    return quoted(from + to) + " switches hands: get " + to + " ready with your " + handName(*second) +
           " hand while the other types " + from + ".";
}

/// What one drill saw of a focus target, or nullptr when it did not type it.
const domain::TargetObservation *observedIn(const TargetAssessment &before, const domain::AttemptObservations &drill) {
    const std::vector<domain::TargetObservation> &seen = before.kind == SkillTargetKind::Key      ? drill.keys
                                                         : before.kind == SkillTargetKind::Bigram ? drill.bigrams
                                                                                                  : drill.trigrams;
    const domain::TargetObservation *observed = nullptr;
    for (const domain::TargetObservation &observation : seen) {
        if (observation.target == before.target && observation.exposures > 0) {
            observed = &observation;
        }
    }
    return observed;
}

/// A target that was a focus for its pauses alone is judged on them; the pause against the drill's usual one, or
/// nothing when it cannot be told.
std::optional<double> pauseNow(const TargetAssessment &before, const domain::TargetObservation &observed,
                               const domain::AttemptObservations &drill) {
    if (!before.slow || before.weak || observed.timed <= 0 || drill.medianLatencyMs <= 0.0) {
        return std::nullopt;
    }
    return observed.totalLatencyMs / static_cast<double>(observed.timed) / drill.medianLatencyMs;
}

double missRate(const domain::TargetObservation &observed) {
    return static_cast<double>(observed.errors) / static_cast<double>(observed.exposures);
}

}  // namespace

std::map<std::string, std::string> commonSlips(const domain::UserProfile &profile, std::size_t recentAttempts) {
    std::map<std::string, std::map<std::string, std::size_t>> counts;
    const auto &history = profile.history();
    const std::size_t from = history.size() > recentAttempts ? history.size() - recentAttempts : 0;
    for (std::size_t i = from; i < history.size(); ++i) {
        for (const domain::KeyErrorSummary &key : history[i].keyErrors) {
            for (const domain::TypedKeyErrorSummary &typed : key.typedKeySubstitutions) {
                counts[key.expectedKey][typed.typedKey] += typed.substitutions;
            }
        }
    }
    std::map<std::string, std::string> slips;
    for (const auto &[expected, typedCounts] : counts) {
        std::string top;
        std::size_t best = 0;
        std::size_t runnerUp = 0;
        for (const auto &[typed, count] : typedCounts) {
            if (count > best) {
                runnerUp = best;
                best = count;
                top = typed;
            } else if (count > runnerUp) {
                runnerUp = count;
            }
        }
        if (best >= 2 && best > runnerUp) {
            slips[expected] = top;
        }
    }
    return slips;
}

std::vector<FocusInsight> coachFocus(const std::vector<TargetAssessment> &focus, const SkillReport &report,
                                     const std::map<std::string, std::string> &slips, const KeyboardLayout &layout) {
    std::vector<FocusInsight> insights;
    for (const TargetAssessment &target : focus) {
        FocusInsight insight;
        insight.target = target.target == "space" ? "space" : targetName(target);
        insight.finding = finding(target, report);
        insight.label = label(target);
        insight.tip = target.kind == SkillTargetKind::Key ? keyTip(target, slips, layout) : runTip(target, layout);
        if (const std::size_t space = insight.tip.find(' ');
            space > 1 && insight.tip.front() >= 'a' && insight.tip.front() <= 'z') {
            insight.tip.front() = static_cast<char>(insight.tip.front() - 'a' + 'A');
        }
        const std::string corrections = " You often fix it: slow down a touch.";
        if (target.corrected >= 3 && target.corrected * 2 > target.exposures &&
            insight.tip.size() + corrections.size() <= kLongestTip) {
            insight.tip += corrections;
        }
        insights.push_back(std::move(insight));
    }
    return insights;
}

std::string describeOutcome(const TargetAssessment &before, const domain::AttemptObservations &drill) {
    const domain::TargetObservation *observed = observedIn(before, drill);
    if (!observed) {
        return {};
    }
    const std::string name = (before.target == "space" ? "space" : targetName(before)) + ": ";
    if (const std::optional<double> now = pauseNow(before, *observed, drill)) {
        return name + "pause " + ratio(*now) + " usual, was " + ratio(before.slowness);
    }
    const std::string presses = std::to_string(observed->exposures);
    if (observed->errors == 0) {
        return name + "no slips in " + presses + ", was " + percent(before.errorRate);
    }
    return name + "missed " + std::to_string(observed->errors) + " of " + presses + " (" + percent(missRate(*observed)) +
           "), was " + percent(before.errorRate);
}

std::string outcomeLabel(const TargetAssessment &before, const domain::AttemptObservations &drill) {
    const domain::TargetObservation *observed = observedIn(before, drill);
    if (!observed) {
        return {};
    }
    const std::string arrow = " \xE2\x86\x92 ";  // →
    if (const std::optional<double> now = pauseNow(before, *observed, drill)) {
        return ratio(before.slowness) + arrow + ratio(*now);
    }
    return percent(before.errorRate) + arrow + percent(missRate(*observed));
}

std::string describeRun(const domain::AttemptObservations &run) {
    const domain::TargetObservation *missed = nullptr;
    const domain::TargetObservation *paused = nullptr;
    double longest = 1.5;  // a pause has to be half as long again as usual to stand out
    for (const domain::TargetObservation &key : run.keys) {
        if (key.errors >= 2 && (!missed || key.errors > missed->errors)) {
            missed = &key;
        }
        if (key.timed >= 3 && run.medianLatencyMs > 0.0) {
            const double pause = key.totalLatencyMs / static_cast<double>(key.timed) / run.medianLatencyMs;
            if (pause >= longest) {
                longest = pause;
                paused = &key;
            }
        }
    }
    std::string text;
    if (missed) {
        text = "Most missed: " + keyName(missed->target == "space" ? " " : missed->target) + " (" +
               std::to_string(missed->errors) + " of " + std::to_string(missed->exposures) + ")";
    }
    if (paused) {
        text += (text.empty() ? "Longest pause: " : " \xC2\xB7 longest pause: ") +
                keyName(paused->target == "space" ? " " : paused->target) + " (" + ratio(longest) + " usual)";
    }
    return text;
}

}  // namespace typing::application
