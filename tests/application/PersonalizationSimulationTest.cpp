// The outside judge for personalized practice: simulated typists with weaknesses planted on purpose type real
// passages through the real Attempt, keystroke by keystroke, with timing, slips, fixes and slips left in. The model
// must find what was planted, raise no false alarms on an even typist, let go of a weakness once it is fixed, and
// help a learning typist improve faster than ordinary practice does.
//
// Everything is seeded and every random draw comes from mt19937's raw output (fixed by the standard), so the numbers
// are the same on every platform. Run the program to see them.
//
// Each bar is set from the rates measured over 200 learners, low enough that a correct model fails it by chance about
// once in a hundred runs (60 learners give that room while still catching most drops of 15 points). A change to the
// passages reshuffles every learner, so the numbers move by a few each time: that is sampling, not a regression.

#include "application/ExerciseGenerator.h"
#include "application/KeySet.h"
#include "application/SkillAssessor.h"
#include "application/Utf8.h"
#include "domain/Attempt.h"
#include "domain/SkillModel.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <random>
#include <string>
#include <vector>

using namespace typing::application;
using typing::domain::Attempt;
using typing::domain::SkillModel;
using typing::domain::SkillTargetKind;

namespace {

constexpr std::size_t kSessionCharacters = 300;
constexpr unsigned kSeeds = 60;

double uniform(std::mt19937 &rng) { return static_cast<double>(rng()) / 4294967296.0; }

/// A standard normal draw (Box-Muller on the raw generator, so it is the same everywhere).
double normal(std::mt19937 &rng) {
    const double u1 = std::max(uniform(rng), 1e-12);
    const double u2 = uniform(rng);
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(6.283185307179586 * u2);
}

/// A key next to `c` on a US keyboard: what a slip usually types.
char32_t neighbour(char32_t c, std::mt19937 &rng) {
    static const std::map<char32_t, std::u32string> near{
        {U'q', U"wa"}, {U'w', U"qes"}, {U'e', U"wrd"}, {U'r', U"etf"}, {U't', U"ryg"}, {U'y', U"tuh"}, {U'u', U"yij"},
        {U'i', U"uok"}, {U'o', U"ipl"}, {U'p', U"ol"}, {U'a', U"qsz"}, {U's', U"adw"}, {U'd', U"sfe"}, {U'f', U"dgr"},
        {U'g', U"fht"}, {U'h', U"gjy"}, {U'j', U"hku"}, {U'k', U"jli"}, {U'l', U"ko"}, {U'z', U"xa"}, {U'x', U"zcs"},
        {U'c', U"xvd"}, {U'v', U"cbf"}, {U'b', U"vng"}, {U'n', U"bmh"}, {U'm', U"nj"}, {U' ', U"bnm"}};
    const char32_t lower = (c >= U'A' && c <= U'Z') ? c + 32 : c;
    const auto found = near.find(lower);
    if (found == near.end()) {
        return lower == U'x' ? U'z' : U'x';
    }
    return found->second[rng() % found->second.size()];
}

char32_t lowerOf(char32_t c) { return (c >= U'A' && c <= U'Z') ? c + 32 : c; }

/// A simulated typist. Error chances are per first try at a character; pair entries add to the second letter's
/// chance (or pause) when it follows the first.
struct Typist {
    double baseError = 0.03;
    std::map<char32_t, double> keyError;
    std::map<std::u32string, double> pairError;
    std::map<char32_t, double> keySlowness;
    double medianMs = 210.0;
    double spread = 0.25;
    double correctionRate = 0.7;
    /// Share of a weakness that one press of it wears away (0: never improves).
    double learning = 0.0;

    double errorChance(char32_t previous, char32_t c) const {
        double chance = baseError;
        if (const auto found = keyError.find(lowerOf(c)); found != keyError.end()) {
            chance = found->second;
        }
        if (const auto found = pairError.find(std::u32string{lowerOf(previous), lowerOf(c)}); found != pairError.end()) {
            chance += found->second;
        }
        return std::min(chance, 0.95);
    }

    void practise(char32_t previous, char32_t c) {
        if (learning <= 0.0) {
            return;
        }
        if (auto found = keyError.find(lowerOf(c)); found != keyError.end()) {
            found->second = baseError + (found->second - baseError) * (1.0 - learning);
        }
        if (auto found = pairError.find(std::u32string{lowerOf(previous), lowerOf(c)}); found != pairError.end()) {
            found->second *= 1.0 - learning;
        }
    }

    /// Types `text` into a fresh attempt the way this typist would.
    Attempt type(const std::string &text, std::mt19937 &rng) {
        Attempt attempt(text);
        const std::u32string prompt = fromUtf8(text);
        Attempt::TimePoint now{};
        const auto pause = [&](char32_t c) {
            double slow = 1.0;
            if (const auto found = keySlowness.find(lowerOf(c)); found != keySlowness.end()) {
                slow = found->second;
            }
            return std::chrono::microseconds(static_cast<long long>(medianMs * slow * std::exp(spread * normal(rng)) * 1000.0));
        };
        for (std::size_t i = 0; i < prompt.size(); ++i) {
            const char32_t previous = i > 0 ? prompt[i - 1] : U' ';
            const char32_t c = prompt[i];
            now += pause(c);
            if (uniform(rng) < errorChance(previous, c)) {
                attempt.applyInput(neighbour(c, rng), now);
                if (uniform(rng) < correctionRate) {
                    now += pause(U' ');
                    attempt.backspace(now);
                    now += pause(c);
                    attempt.applyInput(c, now);
                }
            } else {
                attempt.applyInput(c, now);
            }
            practise(previous, c);
        }
        return attempt;
    }
};

/// One session: a passage typed and recorded. Personalized sessions build the passage from the model; ordinary ones
/// use review words only.
void session(Typist &typist, SkillModel &model, const KeySet &keys, bool personalized, std::mt19937 &rng) {
    static const ExerciseGenerator generator;
    std::vector<TargetAssessment> focus;
    if (personalized) {
        const SkillReport report = assessSkills(model, keys);
        if (report.sufficientData) {
            focus = chooseFocus(report, 3, rng);
        }
    }
    const std::string text = generator.generate(focus, keys, kSessionCharacters, rng).text;
    assert(keys.allowsText(text));
    model.record(typist.type(text, rng).observations());
}

std::size_t rankOf(const SkillReport &report, SkillTargetKind kind, const std::string &target) {
    for (std::size_t i = 0; i < report.ranked.size(); ++i) {
        if (report.ranked[i].kind == kind && report.ranked[i].target == target) {
            return i;
        }
    }
    return report.ranked.size();
}

const std::vector<char32_t> kCommonLetters{U'e', U't', U'a', U'o', U'i', U'n', U's', U'h', U'r', U'd',
                                          U'l', U'u', U'c', U'm', U'w', U'f', U'g', U'y', U'p', U'b'};

std::string utf8(char32_t c) { return toUtf8(c); }

// --- the judge ------------------------------------------------------------------------------------------------------

/// Where `a` and `b` would rank among keys sorted by lifetime error counts (shrunk toward the average): an oracle
/// that sees every press ever made, the best any ranking could do with this evidence.
bool oracleRanksBothInTop(const SkillModel &model, const std::string &a, const std::string &b, std::size_t top) {
    double errors = 0.0;
    double presses = 0.0;
    for (const auto &skill : model.targets()) {
        if (skill.kind == SkillTargetKind::Key) {
            errors += static_cast<double>(skill.errors);
            presses += static_cast<double>(skill.exposures);
        }
    }
    std::vector<std::pair<double, std::string>> ranked;
    for (const auto &skill : model.targets()) {
        if (skill.kind == SkillTargetKind::Key) {
            ranked.push_back({-(static_cast<double>(skill.errors) + 20.0 * errors / presses) /
                                  (static_cast<double>(skill.exposures) + 20.0),
                              skill.target});
        }
    }
    std::sort(ranked.begin(), ranked.end());
    std::size_t hits = 0;
    for (std::size_t i = 0; i < std::min(top, ranked.size()); ++i) {
        hits += (ranked[i].second == a || ranked[i].second == b) ? 1 : 0;
    }
    return hits == 2;
}

// Two keys slipped six times as often as the rest rank among the top three targets after four ordinary sessions,
// nearly as often as an oracle with every lifetime count finds them, and are in the pool focus is drawn from. Over 200
// learners: 83% (oracle 88.5%), and 94% in the pool. Four sessions is not always enough evidence for a rare letter, for
// the oracle either: that is luck of the draw, not a fault to tune away.
void judgeFindsPlantedWeakKeys() {
    unsigned found = 0;
    unsigned oracle = 0;
    unsigned inFocusPool = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(seed);
        Typist typist;
        const char32_t first = kCommonLetters[rng() % kCommonLetters.size()];
        char32_t second = first;
        while (second == first) second = kCommonLetters[rng() % kCommonLetters.size()];
        typist.keyError = {{first, 0.18}, {second, 0.18}};
        SkillModel model;
        for (int i = 0; i < 4; ++i) session(typist, model, KeySet{}, false, rng);
        const SkillReport report = assessSkills(model, KeySet{});
        const std::size_t a = rankOf(report, SkillTargetKind::Key, utf8(first));
        const std::size_t b = rankOf(report, SkillTargetKind::Key, utf8(second));
        found += (a < 3 && b < 3) ? 1 : 0;
        oracle += oracleRanksBothInTop(model, utf8(first), utf8(second), 3) ? 1 : 0;
        inFocusPool += (a < 9 && b < 9) ? 1 : 0;
    }
    std::printf("planted weak keys: both top-3 in %u/%u (oracle %u/%u), both in the focus pool in %u/%u\n", found,
                kSeeds, oracle, kSeeds, inFocusPool, kSeeds);
    assert(found + kSeeds / 10 >= oracle);
    assert(found >= kSeeds * 72 / 100);
    assert(inFocusPool >= kSeeds * 87 / 100);
}

// A pair slipped on far more than its last key alone is found as a pair, above that key. Over 200 learners: top-3 82.5%,
// above its key 88.5%.
void judgeFindsAPlantedWeakPair() {
    const std::vector<std::u32string> pairs{U"th", U"he", U"in", U"er", U"an", U"re", U"on", U"at", U"en", U"nd"};
    unsigned found = 0;
    unsigned aboveKey = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(100 + seed);
        Typist typist;
        const std::u32string pair = pairs[seed % pairs.size()];
        typist.pairError = {{pair, 0.30}};
        SkillModel model;
        for (int i = 0; i < 5; ++i) session(typist, model, KeySet{}, false, rng);
        const SkillReport report = assessSkills(model, KeySet{});
        const std::size_t pairRank = rankOf(report, SkillTargetKind::Bigram, toUtf8(pair[0]) + toUtf8(pair[1]));
        const std::size_t keyRank = rankOf(report, SkillTargetKind::Key, toUtf8(pair[1]));
        found += pairRank < 3 ? 1 : 0;
        aboveKey += pairRank < keyRank ? 1 : 0;
    }
    std::printf("planted weak pair: top-3 in %u/%u, above its last key in %u/%u\n", found, kSeeds, aboveKey, kSeeds);
    assert(found >= kSeeds * 7 / 10);
    assert(aboveKey >= kSeeds * 78 / 100);
}

// A key typed right but slowly (twice the usual pause) is found from timing alone.
void judgeFindsAPlantedSlowKey() {
    unsigned found = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(200 + seed);
        Typist typist;
        const char32_t slow = kCommonLetters[rng() % kCommonLetters.size()];
        typist.keySlowness = {{slow, 2.0}};
        SkillModel model;
        for (int i = 0; i < 4; ++i) session(typist, model, KeySet{}, false, rng);
        const SkillReport report = assessSkills(model, KeySet{});
        found += rankOf(report, SkillTargetKind::Key, utf8(slow)) < 2 ? 1 : 0;
    }
    std::printf("planted slow key: top-2 in %u/%u\n", found, kSeeds);
    assert(found >= kSeeds * 9 / 10);
}

// An even typist has no weakness to find: nothing should be reported as one.
void judgeRaisesNoFalseAlarmsOnAnEvenTypist() {
    unsigned alarms = 0;
    unsigned sessionsWithAlarm = 0;
    double worstExcess = 0.0;
    double worstSlowness = 0.0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(300 + seed);
        Typist typist;
        SkillModel model;
        for (int i = 0; i < 6; ++i) session(typist, model, KeySet{}, false, rng);
        const SkillReport report = assessSkills(model, KeySet{});
        unsigned here = 0;
        for (const TargetAssessment &item : report.ranked) {
            worstExcess = std::max(worstExcess, item.excess);
            worstSlowness = std::max(worstSlowness, item.slowness);
            if (item.weak || item.slow) {  // what the learner would be told is a weakness: see explainFocus
                ++here;
            }
        }
        alarms += here;
        sessionsWithAlarm += here > 0 ? 1 : 0;
    }
    std::printf("even typist: %u false alarms over %u learners (%u with any); worst excess %.3f, worst slowness %.2f\n",
                alarms, kSeeds, sessionsWithAlarm, worstExcess, worstSlowness);
    assert(sessionsWithAlarm <= kSeeds / 10);
}

// Once a weak key is fixed, it stops being a focus within a few personalized sessions. Over 200 learners: a median of 3,
// nine in ten within 6, the slowest 10. (A learner whose weakness was not found in the first place is left out: finding
// it is the other judges' job.)
void judgeLetsGoOfAFixedWeakness() {
    std::vector<int> sessionsToRelease;
    unsigned notFound = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(400 + seed);
        Typist typist;
        const char32_t weak = kCommonLetters[rng() % 12];
        typist.keyError = {{weak, 0.2}};
        SkillModel model;
        for (int i = 0; i < 5; ++i) session(typist, model, KeySet{}, true, rng);
        if (rankOf(assessSkills(model, KeySet{}), SkillTargetKind::Key, utf8(weak)) >= 3) {
            ++notFound;
            continue;
        }
        typist.keyError.clear();  // fixed
        int sessions = 0;
        while (sessions < 12) {
            session(typist, model, KeySet{}, true, rng);
            ++sessions;
            const SkillReport report = assessSkills(model, KeySet{});
            if (rankOf(report, SkillTargetKind::Key, utf8(weak)) >= 3) break;
        }
        sessionsToRelease.push_back(sessions);
    }
    std::sort(sessionsToRelease.begin(), sessionsToRelease.end());
    const int median = sessionsToRelease[sessionsToRelease.size() / 2];
    const int ninetieth = sessionsToRelease[sessionsToRelease.size() * 9 / 10];
    std::printf("fixed weakness released after a median of %d sessions, nine in ten within %d (slowest %d; %u not "
                "found to begin with)\n",
                median, ninetieth, sessionsToRelease.back(), notFound);
    assert(notFound <= kSeeds / 10);
    assert(median <= 4);
    assert(ninetieth <= 7);
}

// The point of it all: a typist who improves with practice improves faster on personalized drills than on ordinary
// passages of the same length, because the drills spend the presses where the weaknesses are. Over 200 learners: 17%
// of the weakness left against 27%, better for 95.5% of learners.
void judgePersonalizedPracticeBeatsOrdinaryPractice() {
    double personalizedLeft = 0.0;
    double ordinaryLeft = 0.0;
    unsigned wins = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 pick(500 + seed);
        Typist start;
        start.learning = 0.02;
        for (int i = 0; i < 3; ++i) {
            start.keyError[kCommonLetters[pick() % kCommonLetters.size()]] = 0.2;
        }
        start.pairError[U"th"] = 0.15;
        const auto remaining = [&start](const Typist &typist) {
            double left = 0.0;
            for (const auto &[key, chance] : typist.keyError) left += chance - start.baseError;
            for (const auto &[pair, chance] : typist.pairError) left += chance;
            return left;
        };
        double results[2];
        for (int arm = 0; arm < 2; ++arm) {
            std::mt19937 rng(600 + seed);
            Typist typist = start;
            SkillModel model;
            for (int i = 0; i < 10; ++i) session(typist, model, KeySet{}, arm == 0, rng);
            results[arm] = remaining(typist) / remaining(start);
        }
        personalizedLeft += results[0];
        ordinaryLeft += results[1];
        wins += results[0] < results[1] ? 1 : 0;
    }
    personalizedLeft /= kSeeds;
    ordinaryLeft /= kSeeds;
    std::printf("weakness left after 10 sessions: personalized %.0f%%, ordinary %.0f%% (personalized better for %u/%u)\n",
                personalizedLeft * 100.0, ordinaryLeft * 100.0, wins, kSeeds);
    assert(wins >= kSeeds * 85 / 100);
    assert(personalizedLeft < ordinaryLeft * 0.75);
}

// In a lesson, practice stays inside the keys taught so far, and still finds the weakness among them.
void judgeStaysInsideTheCurriculum() {
    const KeySet lessonSix = KeySet::fromKeys({"j", "f", "u", "r", "k", "d", "e", "i", "c", "g", "n", "space"});
    unsigned found = 0;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
        std::mt19937 rng(700 + seed);
        Typist typist;
        typist.keyError = {{U'k', 0.2}};
        SkillModel model;
        for (int i = 0; i < 4; ++i) session(typist, model, lessonSix, true, rng);  // session() checks every passage
        found += rankOf(assessSkills(model, lessonSix), SkillTargetKind::Key, "k") < 2 ? 1 : 0;
    }
    std::printf("lesson keys only: weak k found top-2 in %u/%u\n", found, kSeeds);
    assert(found >= kSeeds * 9 / 10);
}

}  // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // the numbers show even when a check fails
    judgeFindsPlantedWeakKeys();
    judgeFindsAPlantedWeakPair();
    judgeFindsAPlantedSlowKey();
    judgeRaisesNoFalseAlarmsOnAnEvenTypist();
    judgeLetsGoOfAFixedWeakness();
    judgePersonalizedPracticeBeatsOrdinaryPractice();
    judgeStaysInsideTheCurriculum();
    return 0;
}
