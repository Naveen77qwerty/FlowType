#include "application/ExerciseGenerator.h"

#include "application/Utf8.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string_view>
#include <utility>

namespace typing::application {

namespace {

using domain::SkillTargetKind;

/// Share of words drawn for a focus target; the rest are review words.
constexpr double kFocusShare = 0.7;
/// A word is not reused within this many words.
constexpr std::size_t kNoRepeatWindow = 4;
/// How much each earlier use of a word cuts its chance of being drawn again...
constexpr double kReusePenalty = 2.0;
/// ...and the most uses of one word in a passage. A focus with fewer words than it needs gets key patterns instead.
constexpr int kMostUsesOfAWord = 3;
/// Fewer usable words than this and key patterns fill in for review words.
constexpr std::size_t kFewestWords = 8;

/// A uniform draw in [0, 1). mt19937's output is fixed by the standard, so a seed always builds the same passage.
double uniform(std::mt19937 &rng) {
    return static_cast<double>(rng()) / 4294967296.0;
}

/// An index drawn with probability proportional to its weight; weights must not all be zero.
std::size_t weightedPick(const std::vector<double> &weights, std::mt19937 &rng) {
    double total = 0.0;
    for (double weight : weights) {
        total += weight;
    }
    double ticket = uniform(rng) * total;
    for (std::size_t i = 0; i + 1 < weights.size(); ++i) {
        ticket -= weights[i];
        if (ticket < 0.0) {
            return i;
        }
    }
    return weights.size() - 1;
}

std::size_t occurrences(const std::string &word, const std::string &target) {
    std::size_t count = 0;
    for (std::size_t at = word.find(target); at != std::string::npos; at = word.find(target, at + 1)) {
        ++count;
    }
    return count;
}

/// How a focus target is practised.
enum class Practice { InWords, Spaces, AfterWord, Ignored };

Practice practiceFor(const TargetAssessment &target) {
    if (target.kind != SkillTargetKind::Key) {
        return Practice::InWords;
    }
    if (target.target == "space") {
        return Practice::Spaces;
    }
    if (target.target == "," || target.target == "." || target.target == ";") {
        return Practice::AfterWord;
    }
    const std::u32string letters = fromUtf8(target.target);
    if (letters.size() == 1 && letters[0] != U'\n' && letters[0] != U'\t' && letters[0] != U'/' &&
        letters[0] != U'\'') {
        return Practice::InWords;  // letters, and digits and symbols, which patterns cover when no word has them
    }
    return Practice::Ignored;
}

/// Rude words a made-up pattern could spell by chance ("d" + "ick"). A pattern containing one is drawn again.
constexpr std::string_view kRude[] = {"anal", "anus", "arse", "ass",  "bitch", "boob", "cock", "coon", "crap",
                                      "cum",  "cunt", "dick", "dyke", "fag",   "fuck", "gook", "homo", "jizz",
                                      "kike", "knob", "nazi", "nig",  "piss",  "poo",  "porn", "prick", "puss",
                                      "rape", "sex",  "shit", "slut", "spic",  "tit",  "turd", "twat",  "wank",
                                      "whore"};

/// A short made-up token stressing `target`, from the keys given: "jfj", "ffjf"; for a run, the run with a letter
/// on either side.
std::string draftPattern(const std::string &target, const std::vector<std::string> &others, std::mt19937 &rng) {
    const auto other = [&]() { return others.empty() ? target : others[rng() % others.size()]; };
    if (fromUtf8(target).size() > 1) {
        return uniform(rng) < 0.5 ? target + other() : other() + target;
    }
    switch (rng() % 4) {
        case 0: return target + other() + target;
        case 1: return target + target + other();
        case 2: return other() + target + target + other();
        default: return other() + target + other() + target;
    }
}

/// A made-up token for `target` that spells nothing rude. A digit is practised in numbers, from the digits allowed.
std::string pattern(const std::string &target, const std::vector<std::string> &letters,
                    const std::vector<std::string> &digits, std::mt19937 &rng) {
    const bool digit = target.size() == 1 && target.front() >= '0' && target.front() <= '9';
    const auto spellsSomethingRude = [&target](const std::string &token) {
        return std::any_of(std::begin(kRude), std::end(kRude), [&](std::string_view rude) {
            return token.find(rude) != std::string::npos && target.find(rude) == std::string::npos;
        });
    };
    for (int attempt = 0; attempt < 16; ++attempt) {
        std::string token = draftPattern(target, digit ? digits : letters, rng);
        if (!spellsSomethingRude(token)) {
            return token;
        }
    }
    return target + target;
}

/// The single-letter keys allowed, for making patterns.
std::vector<std::string> allowedLetters(const KeySet &allowed) {
    std::vector<std::string> letters;
    for (char letter = 'a'; letter <= 'z'; ++letter) {
        const std::string key(1, letter);
        if (allowed.allowsKey(key)) {
            letters.push_back(key);
        }
    }
    return letters;
}

/// The digit keys allowed, for making numbers.
std::vector<std::string> allowedDigits(const KeySet &allowed) {
    std::vector<std::string> digits;
    for (char digit = '0'; digit <= '9'; ++digit) {
        if (allowed.allowsKey(std::string(1, digit))) {
            digits.emplace_back(1, digit);
        }
    }
    return digits;
}

std::string percent(double rate) {
    return std::to_string(static_cast<int>(std::lround(rate * 100.0))) + "%";
}

std::string displayName(const TargetAssessment &target) {
    if (target.kind != SkillTargetKind::Key) {
        return "\"" + target.target + "\"";
    }
    if (target.target == ",") return "comma";
    if (target.target == ".") return "full stop";
    if (target.target == ";") return "semicolon";
    if (target.target == "'") return "apostrophe";
    if (target.target == "/") return "slash";
    if (target.target == "\n") return "enter";
    if (target.target == "\t") return "tab";
    return target.target;
}

}  // namespace

ExerciseGenerator::ExerciseGenerator(std::vector<std::string> words) : words_(std::move(words)) {}

PersonalizedExercise ExerciseGenerator::generate(const std::vector<TargetAssessment> &focus, const KeySet &allowed,
                                                 std::size_t characters, std::mt19937 &rng) const {
    // Words the learner can type, common ones weighing more.
    std::vector<std::size_t> usable;
    std::vector<double> familiarity;
    for (std::size_t rank = 0; rank < words_.size(); ++rank) {
        if (!words_[rank].empty() && allowed.allowsText(words_[rank])) {
            usable.push_back(rank);
            familiarity.push_back(1.0 / std::sqrt(1.0 + static_cast<double>(rank) / 100.0));
        }
    }
    const std::vector<std::string> letters = allowedLetters(allowed);
    const std::vector<std::string> digits = allowedDigits(allowed);

    std::vector<TargetAssessment> targets;
    for (const TargetAssessment &target : focus) {
        if (practiceFor(target) != Practice::Ignored && allowed.allowsText(target.target == "space" ? " " : target.target)) {
            targets.push_back(target);
        }
    }
    // Every focus target gets a fair share, the weakest the most.
    double strongest = 0.0;
    for (const TargetAssessment &target : targets) {
        strongest = std::max(strongest, target.priority);
    }
    std::vector<double> targetWeights;
    for (const TargetAssessment &target : targets) {
        targetWeights.push_back(std::max(target.priority, 0.4 * strongest) + 1e-9);
    }

    std::vector<std::string> chosen;
    std::vector<char> punctuation;  // after each chosen word, or 0
    std::size_t length = 0;
    const auto recentlyUsed = [&chosen](const std::string &word) {
        const std::size_t from = chosen.size() > kNoRepeatWindow ? chosen.size() - kNoRepeatWindow : 0;
        return std::find(chosen.begin() + static_cast<std::ptrdiff_t>(from), chosen.end(), word) != chosen.end();
    };
    // A word drawn from `weights` (over `usable`) that was not used just now, or "" when none can be found. Each use
    // makes a word less likely again, so a focus carried by only a few words still reads varied.
    std::vector<int> uses(usable.size(), 0);
    const auto drawWord = [&](const std::vector<double> &weights) -> std::string {
        std::vector<double> fresh(weights.size());
        for (std::size_t i = 0; i < weights.size(); ++i) {
            fresh[i] = uses[i] >= kMostUsesOfAWord ? 0.0 : weights[i] / (1.0 + kReusePenalty * uses[i]);
        }
        if (std::all_of(fresh.begin(), fresh.end(), [](double weight) { return weight <= 0.0; })) {
            return {};
        }
        for (int attempt = 0; attempt < 8; ++attempt) {
            const std::size_t pick = weightedPick(fresh, rng);
            const std::string &word = words_[usable[pick]];
            if (!recentlyUsed(word)) {
                ++uses[pick];
                return word;
            }
        }
        return {};
    };
    const auto reviewWord = [&]() -> std::string {
        if (usable.size() >= kFewestWords) {
            if (std::string word = drawWord(familiarity); !word.empty()) {
                return word;
            }
        }
        return letters.empty() ? std::string{} : pattern(letters[rng() % letters.size()], letters, digits, rng);
    };

    while (length < characters) {
        std::string word;
        char after = 0;
        if (!targets.empty() && uniform(rng) < kFocusShare) {
            const TargetAssessment &target = targets[weightedPick(targetWeights, rng)];
            const Practice practice = practiceFor(target);
            if (practice == Practice::InWords) {
                std::vector<double> weights(usable.size());
                for (std::size_t i = 0; i < usable.size(); ++i) {
                    weights[i] = familiarity[i] * static_cast<double>(occurrences(words_[usable[i]], target.target));
                }
                word = drawWord(weights);
                if (word.empty()) {
                    word = pattern(target.target, letters, digits, rng);
                }
            } else if (practice == Practice::Spaces) {
                std::vector<double> weights(usable.size());
                for (std::size_t i = 0; i < usable.size(); ++i) {
                    weights[i] = words_[usable[i]].size() <= 3 ? familiarity[i] : 0.0;
                }
                word = drawWord(weights);
            } else {
                after = target.target.front();
            }
        }
        if (word.empty()) {
            word = reviewWord();
        }
        if (word.empty()) {
            break;  // no keys to make anything from
        }
        length += word.size() + (chosen.empty() ? 0 : 1) + (after ? 1 : 0);
        chosen.push_back(std::move(word));
        punctuation.push_back(after);
    }

    // Sentences once the full stop is taught: capitals too once shift is.
    const bool stops = allowed.allowsKey(".");
    const bool capitals = allowed.allowsText("A");
    const bool sentences = stops && chosen.size() >= 3;
    if (sentences) {
        std::size_t sentenceEnd = 4 + rng() % 5;
        for (std::size_t i = 0; i < chosen.size(); ++i) {
            if (i == sentenceEnd) {
                punctuation[i] = '.';
                sentenceEnd = i + 5 + rng() % 5;
            }
        }
    }
    const auto assemble = [&]() {
        std::string text;
        bool sentenceStart = true;
        for (std::size_t i = 0; i < chosen.size(); ++i) {
            std::string word = chosen[i];
            if (capitals && stops && sentenceStart && word.front() >= 'a' && word.front() <= 'z') {
                word.front() = static_cast<char>(word.front() - 'a' + 'A');
            }
            if (!text.empty()) {
                text += ' ';
            }
            text += word;
            const bool last = i + 1 == chosen.size();
            const char mark = !last ? punctuation[i] : (sentences || punctuation[i] == '.') ? '.' : 0;
            if (mark != 0) {
                text += mark;
            }
            sentenceStart = mark == '.';
        }
        return text;
    };
    // Words were drawn until the passage was long enough; drop the last ones until it fits, full stops included.
    std::string text = assemble();
    while (text.size() > characters && chosen.size() > 1) {
        chosen.pop_back();
        punctuation.pop_back();
        text = assemble();
    }
    return {std::move(text), focus};
}

namespace {

/// "Focus on k, n and "in"" (no full stop).
std::string focusLine(const std::vector<TargetAssessment> &focus) {
    std::string text = "Focus on ";
    for (std::size_t i = 0; i < focus.size(); ++i) {
        if (i > 0) {
            text += i + 1 == focus.size() ? " and " : ", ";
        }
        text += displayName(focus[i]);
    }
    return text;
}

}  // namespace

std::string explainFocusBriefly(const std::vector<TargetAssessment> &focus, const SkillReport &report) {
    if (focus.empty()) {
        return {};
    }
    std::string text = focusLine(focus);
    for (const TargetAssessment &target : focus) {
        if (target.weak) {
            text += (target.kind == SkillTargetKind::Key ? ": you miss " : ": you slip on ") + displayName(target) + " " +
                    percent(target.errorRate) + " of the time";
            if (target.kind == SkillTargetKind::Key) {
                text += " (your average is " + percent(report.averageErrorRate) + ")";
            }
            break;
        }
        if (target.slow) {
            char ratio[16];
            std::snprintf(ratio, sizeof ratio, "%.1f", target.slowness);
            text += std::string(": you pause ") + ratio + "x longer than usual before " + displayName(target);
            break;
        }
    }
    return text + ".";
}

std::string explainFocus(const std::vector<TargetAssessment> &focus, const SkillReport &report) {
    if (focus.empty()) {
        return {};
    }
    std::ostringstream text;
    text << focusLine(focus) << '.';
    for (const TargetAssessment &target : focus) {
        text << "\n- " << displayName(target) << ": ";
        if (target.exposures == 0) {
            text << "new: you have hardly typed it yet.";
            continue;
        }
        std::vector<std::string> reasons;
        if (target.weak) {
            if (target.kind == SkillTargetKind::Key) {
                reasons.push_back("you miss it " + percent(target.errorRate) + " of the time (your average is " +
                                  percent(report.averageErrorRate) + ")");
            } else {
                reasons.push_back("you slip on it " + percent(target.errorRate) + " of the time, more than on its last " +
                                  std::string(target.kind == SkillTargetKind::Bigram ? "key" : "pair") + " alone");
            }
        }
        if (target.slow) {
            char ratio[16];
            std::snprintf(ratio, sizeof ratio, "%.1f", target.slowness);
            reasons.push_back(std::string("you pause ") + ratio + "x longer than usual before it");
        }
        if (target.corrected * 2 > target.exposures && target.corrected >= 3) {
            reasons.push_back("you often have to go back and fix it");
        }
        // Signs that are not yet proof are named as what the drill checks.
        const bool maybeWeak = !target.weak && target.excess >= kReportedExcess;
        const bool maybeSlow = !target.slow && target.slowness >= kReportedSlowness;
        if (maybeWeak || maybeSlow) {
            reasons.push_back(std::string("you may be ") + (maybeWeak ? "missing it more than usual" : "") +
                              (maybeWeak && maybeSlow ? " and " : "") + (maybeSlow ? "pausing before it" : "") +
                              "; this drill checks");
        }
        if (reasons.empty()) {
            text << (target.mastered ? "a quick review of one you know." : "worth a check: there is little evidence yet.");
            continue;
        }
        for (std::size_t i = 0; i < reasons.size(); ++i) {
            text << (i == 0 ? "" : ", and ") << reasons[i];
        }
        text << '.';
    }
    return text.str();
}

}  // namespace typing::application
