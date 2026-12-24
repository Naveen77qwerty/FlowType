#include "application/ExerciseGenerator.h"
#include "application/KeySet.h"
#include "application/SkillAssessor.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <map>
#include <random>
#include <string>

using typing::application::ExerciseGenerator;
using typing::application::KeySet;
using typing::application::PersonalizedExercise;
using typing::application::SkillReport;
using typing::application::TargetAssessment;
using typing::application::assessSkills;
using typing::application::chooseFocus;
using typing::domain::AttemptObservations;
using typing::domain::SkillModel;
using typing::domain::SkillTargetKind;
using typing::domain::TargetObservation;

namespace {

TargetObservation key(std::string name, std::size_t exposures, std::size_t errors, double latencyMs = 0.0) {
    return {std::move(name), exposures, errors, 0, latencyMs * static_cast<double>(exposures - errors), latencyMs > 0.0 ? exposures - errors : 0};
}

/// A model built from `sessions` identical sessions.
SkillModel modelOf(const AttemptObservations &session, int sessions = 1) {
    SkillModel model;
    for (int i = 0; i < sessions; ++i) {
        model.record(session);
    }
    return model;
}

const TargetAssessment *findIn(const SkillReport &report, SkillTargetKind kind, const std::string &target) {
    for (const TargetAssessment &item : report.ranked) {
        if (item.kind == kind && item.target == target) {
            return &item;
        }
    }
    return nullptr;
}

std::size_t rankOf(const SkillReport &report, SkillTargetKind kind, const std::string &target) {
    for (std::size_t i = 0; i < report.ranked.size(); ++i) {
        if (report.ranked[i].kind == kind && report.ranked[i].target == target) {
            return i;
        }
    }
    return report.ranked.size();
}

// --- KeySet -------------------------------------------------------------------------------------------------------

// Lessons name keys by id ("comma"); saved observations by the character itself (","). Both mean the same key.
void testKeySetUnderstandsLessonKeyIdsAndCharacters() {
    const KeySet keys = KeySet::fromKeys({"j", "f", "space", "comma", "."});
    assert(!keys.unrestricted());
    assert(keys.allowsKey("j") && keys.allowsKey("space") && keys.allowsKey(",") && keys.allowsKey("."));
    assert(!keys.allowsKey("a"));
    assert(keys.allowsText("fj jf, f."));
    assert(!keys.allowsText("fa"));
    assert(!keys.allowsText("Fj"));  // a capital needs shift
    assert(KeySet::fromKeys({"j", "f", "shift"}).allowsText("Fj"));
}

// No curriculum limit at all: every key is fair game.
void testEmptyKeySetAllowsEverything() {
    const KeySet keys;
    assert(keys.unrestricted());
    assert(keys.allowsKey("q") && keys.allowsText("Quick, brown fox?"));
}

// --- assessment ---------------------------------------------------------------------------------------------------

void testNoEvidenceMeansNotEnoughData() {
    assert(!assessSkills(SkillModel{}, KeySet{}).sufficientData);
}

// A key the learner misses far more often than their own average is a weakness; keys at the average are not.
void testAKeyAboveTheLearnersAverageRanksFirst() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1), key("s", 40, 1), key("d", 40, 1), key("k", 40, 8), key("l", 40, 1)};
    const SkillReport report = assessSkills(modelOf(session, 3), KeySet{});
    assert(report.sufficientData);
    assert(report.ranked.front().target == "k");
    const TargetAssessment &k = report.ranked.front();
    assert(k.errorRate > 0.12 && k.errorRate < 0.25);
    assert(k.excess > 0.05);
    assert(findIn(report, SkillTargetKind::Key, "a")->excess < 0.02);
}

// Two presses and one slip is not proof: a target with little evidence is pulled toward the learner's average, so a
// key that is reliably a little weak still ranks above it.
void testLittleEvidenceIsShrunkTowardTheAverage() {
    AttemptObservations session;
    session.keys = {key("a", 60, 2), key("s", 60, 2), key("d", 60, 2), key("k", 60, 9)};
    SkillModel model = modelOf(session, 4);
    AttemptObservations rare;
    rare.keys = {key("z", 2, 1)};
    model.record(rare);
    const SkillReport report = assessSkills(model, KeySet{});
    const TargetAssessment &z = *findIn(report, SkillTargetKind::Key, "z");
    assert(z.errorRate < 0.25);  // far below the raw 50%
    assert(rankOf(report, SkillTargetKind::Key, "k") < rankOf(report, SkillTargetKind::Key, "z"));
}

// Hesitation is a weakness too: a key typed right but slowly is flagged, and how much slower is reported.
void testASlowKeyIsFlaggedEvenWithoutErrors() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1, 180.0), key("s", 40, 1, 180.0), key("d", 40, 1, 180.0), key("f", 40, 1, 180.0),
                    key("g", 40, 1, 420.0)};
    const SkillReport report = assessSkills(modelOf(session, 3), KeySet{});
    assert(report.ranked.front().target == "g");
    assert(report.ranked.front().slowness > 1.5);
    assert(findIn(report, SkillTargetKind::Key, "a")->slowness < 1.2);
}

// A run of letters is judged against its last key: if "h" is weak everywhere, "th" adds nothing; if "h" is only weak
// after "t" (and the evidence says so credibly), the run itself is the weakness and "h" elsewhere is fine.
void testARunIsJudgedByWhatItAddsBeyondItsLastKey() {
    AttemptObservations weakKey;
    weakKey.keys = {key("t", 60, 1), key("h", 60, 12), key("e", 60, 1), key("s", 60, 1)};
    weakKey.bigrams = {key("th", 30, 6), key("sh", 30, 6)};
    const SkillReport keyReport = assessSkills(modelOf(weakKey, 3), KeySet{});
    assert(keyReport.ranked.front().kind == SkillTargetKind::Key && keyReport.ranked.front().target == "h");
    assert(std::abs(findIn(keyReport, SkillTargetKind::Bigram, "th")->excess) < 0.05);

    AttemptObservations weakRun;
    weakRun.keys = {key("t", 60, 1), key("h", 60, 7), key("e", 60, 1), key("s", 60, 1)};
    weakRun.bigrams = {key("th", 30, 6), key("sh", 30, 0)};
    const SkillReport runReport = assessSkills(modelOf(weakRun, 6), KeySet{});
    const TargetAssessment &th = *findIn(runReport, SkillTargetKind::Bigram, "th");
    assert(th.weak);
    assert(runReport.ranked.front().kind == SkillTargetKind::Bigram && runReport.ranked.front().target == "th");
    assert(!findIn(runReport, SkillTargetKind::Key, "h")->weak);
    assert(findIn(runReport, SkillTargetKind::Bigram, "sh")->excess < 0.0);
}

// A run is not a weakness of its own just because its last key is weak everywhere, even when that key is seldom
// seen anywhere else: with little to go on elsewhere, "k elsewhere" is assumed to be like k overall, not like the
// learner's average key.
void testARunOfAKeyWeakEverywhereIsNotItsOwnWeakness() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1), key("s", 40, 1), key("d", 40, 1), key("e", 40, 1), key("c", 40, 1),
                    key("k", 25, 20)};
    session.bigrams = {key("ck", 15, 12)};
    const SkillReport report = assessSkills(modelOf(session, 3), KeySet{});
    const TargetAssessment &ck = *findIn(report, SkillTargetKind::Bigram, "ck");
    assert(!ck.weak);
    assert(ck.excess < 0.08);
    assert(report.ranked.front().kind == SkillTargetKind::Key && report.ranked.front().target == "k");
}

// Mastery takes plenty of clean evidence over several sessions, never one good run.
void testMasteryNeedsCleanEvidenceAcrossSessions() {
    AttemptObservations session;
    session.keys = {key("a", 30, 0), key("s", 30, 3)};
    const SkillReport once = assessSkills(modelOf(session, 1), KeySet{});
    assert(!findIn(once, SkillTargetKind::Key, "a")->mastered);
    const SkillReport often = assessSkills(modelOf(session, 4), KeySet{});
    assert(findIn(often, SkillTargetKind::Key, "a")->mastered);
    assert(!findIn(often, SkillTargetKind::Key, "s")->mastered);
}

// Mastery means accurate and fluent: a key typed right but slowly is not mastered, and keeps its priority.
void testASlowKeyIsNeverMastered() {
    AttemptObservations session;
    session.keys = {key("a", 30, 1, 200.0), key("s", 30, 1, 200.0), key("d", 30, 1, 200.0), key("g", 30, 0, 400.0)};
    const SkillReport report = assessSkills(modelOf(session, 4), KeySet{});
    const TargetAssessment &g = *findIn(report, SkillTargetKind::Key, "g");
    assert(g.slow && !g.mastered);
    assert(report.ranked.front().target == "g");
}

// There are hundreds of runs of letters, so the worst-looking few on thin evidence are mostly luck: a run is ranked
// on what its evidence can vouch for, and two slips in eight showings do not outrank a steady weakness.
void testARunOnThinEvidenceDoesNotOutrankASteadyWeakness() {
    AttemptObservations session;
    session.keys = {key("a", 60, 1), key("s", 60, 1), key("e", 60, 1), key("t", 60, 1), key("k", 60, 5)};
    session.bigrams = {key("ae", 2, 0), key("st", 30, 1)};
    SkillModel model = modelOf(session, 3);
    AttemptObservations slip;
    slip.keys = {key("a", 20, 0), key("e", 20, 2)};
    slip.bigrams = {key("ae", 2, 2)};
    model.record(slip);
    const SkillReport report = assessSkills(model, KeySet{});
    assert(rankOf(report, SkillTargetKind::Key, "k") < rankOf(report, SkillTargetKind::Bigram, "ae"));
}

// Only keys the learner has been taught are practised, and keys they were taught but have hardly met are explored.
void testOnlyAllowedTargetsAreRankedAndUnseenAllowedKeysAreExplored() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1), key("s", 40, 1), key("q", 40, 20)};
    session.bigrams = {key("qa", 20, 5), key("as", 20, 1)};
    const SkillReport report = assessSkills(modelOf(session, 2), KeySet::fromKeys({"a", "s", "d", "space"}));
    assert(findIn(report, SkillTargetKind::Key, "q") == nullptr);
    assert(findIn(report, SkillTargetKind::Bigram, "qa") == nullptr);
    assert(findIn(report, SkillTargetKind::Bigram, "as") != nullptr);
    const TargetAssessment *d = findIn(report, SkillTargetKind::Key, "d");
    assert(d != nullptr && d->exposures == 0 && d->priority > findIn(report, SkillTargetKind::Key, "a")->priority);
}

// A target is called a weakness only on credible evidence: a few slips more than usual over a handful of presses is
// luck, a steady excess over many is not. Likewise a slow verdict needs enough timed presses.
void testWeakAndSlowVerdictsNeedCredibleEvidence() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1, 200.0), key("s", 40, 1, 200.0), key("d", 40, 1, 200.0), key("f", 40, 1, 200.0),
                    key("j", 40, 1, 200.0), key("n", 40, 3, 200.0), key("k", 40, 9, 200.0), key("l", 40, 1, 300.0),
                    key("z", 2, 0, 600.0)};
    const SkillReport report = assessSkills(modelOf(session, 3), KeySet{});
    const TargetAssessment &k = *findIn(report, SkillTargetKind::Key, "k");
    assert(k.weak && k.standardError > 0.0 && k.excess > 2.0 * k.standardError);
    assert(!findIn(report, SkillTargetKind::Key, "n")->weak);  // 7.5% against a 4% average: could be luck
    assert(!findIn(report, SkillTargetKind::Key, "a")->weak);
    assert(findIn(report, SkillTargetKind::Key, "l")->slow);
    assert(!findIn(report, SkillTargetKind::Key, "z")->slow);  // three times as slow, but only six timed presses
    assert(!findIn(report, SkillTargetKind::Key, "a")->slow);
}

// --- choosing focus -----------------------------------------------------------------------------------------------

// Focus is drawn at random, weighted toward the worst targets, without repeats; the same seed gives the same draw.
void testFocusIsAWeightedDrawWithoutRepeats() {
    AttemptObservations session;
    session.keys = {key("a", 40, 1), key("s", 40, 2), key("d", 40, 1), key("f", 40, 1), key("j", 40, 1),
                    key("k", 40, 12), key("l", 40, 5)};
    const SkillReport report = assessSkills(modelOf(session, 3), KeySet{});

    std::map<std::string, int> picks;
    for (unsigned seed = 0; seed < 200; ++seed) {
        std::mt19937 rng(seed);
        const auto focus = chooseFocus(report, 2, rng);
        assert(focus.size() == 2);
        assert(focus[0].target != focus[1].target);
        for (const auto &item : focus) {
            ++picks[item.target];
        }
    }
    assert(picks["k"] > 150);           // the clear weakness is nearly always in focus...
    assert(picks["k"] < 200);           // ...but not every single time
    assert(picks["l"] > picks["a"]);    // and the next worst beats an average key

    std::mt19937 first(7);
    std::mt19937 second(7);
    const auto a = chooseFocus(report, 3, first);
    const auto b = chooseFocus(report, 3, second);
    assert(a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        assert(a[i].target == b[i].target);
    }
}

// --- exercises ----------------------------------------------------------------------------------------------------

const KeySet kLessonSix = KeySet::fromKeys({"j", "f", "u", "r", "k", "d", "e", "i", "c", "g", "n", "space"});

TargetAssessment focusOn(SkillTargetKind kind, std::string target, double priority = 0.1) {
    TargetAssessment item;
    item.kind = kind;
    item.target = std::move(target);
    item.priority = priority;
    return item;
}

double density(const std::string &text, const std::string &target) {
    std::size_t count = 0;
    for (std::size_t at = text.find(target); at != std::string::npos; at = text.find(target, at + 1)) {
        ++count;
    }
    return static_cast<double>(count) / static_cast<double>(text.size());
}

std::vector<std::string> words(const std::string &text) {
    std::vector<std::string> result;
    std::string word;
    for (char c : text + " ") {
        if (c == ' ') {
            if (!word.empty()) result.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    }
    return result;
}

// A drill only ever asks for keys the learner has been taught, and is about the length asked for.
void testExerciseUsesOnlyAllowedKeys() {
    const ExerciseGenerator generator;
    std::mt19937 rng(1);
    const PersonalizedExercise exercise = generator.generate(
        {focusOn(SkillTargetKind::Key, "k"), focusOn(SkillTargetKind::Bigram, "in")}, kLessonSix, 200, rng);
    assert(kLessonSix.allowsText(exercise.text));
    assert(exercise.text.size() >= 180 && exercise.text.size() <= 260);
    assert(exercise.text.front() != ' ' && exercise.text.back() != ' ');
    assert(exercise.text.find("  ") == std::string::npos);
}

// The point of the drill: its focus targets come up far more often than in ordinary words.
void testExerciseConcentratesOnItsFocus() {
    const ExerciseGenerator generator;
    std::string ordinary;
    for (const std::string &word : generator.words()) {
        if (kLessonSix.allowsText(word)) ordinary += word + " ";
    }
    std::mt19937 rng(2);
    const std::string text = generator.generate({focusOn(SkillTargetKind::Key, "k", 0.2),
                                                 focusOn(SkillTargetKind::Bigram, "ng", 0.1)},
                                                kLessonSix, 240, rng).text;
    assert(density(text, "k") > 2.0 * density(ordinary, "k"));
    assert(density(text, "ng") > 2.0 * density(ordinary, "ng"));
}

// Real words, mostly common ones, never the same word twice in a row.
void testExerciseIsMadeOfVariedRealWords() {
    const ExerciseGenerator generator;
    std::mt19937 rng(3);
    const std::string text = generator.generate({focusOn(SkillTargetKind::Key, "u")}, kLessonSix, 300, rng).text;
    const std::vector<std::string> typed = words(text);
    std::size_t known = 0;
    for (std::size_t i = 0; i < typed.size(); ++i) {
        if (i > 0) assert(typed[i] != typed[i - 1]);
        const auto &list = generator.words();
        known += std::find(list.begin(), list.end(), typed[i]) != list.end() ? 1 : 0;
    }
    assert(known == typed.size());
}

// Even when only a handful of words carry a focus key, no word takes over the passage.
void testNoWordTakesOverThePassage() {
    const ExerciseGenerator generator;
    for (unsigned seed = 0; seed < 10; ++seed) {
        std::mt19937 rng(seed);
        const std::string text = generator.generate({focusOn(SkillTargetKind::Key, "j", 0.2),
                                                     focusOn(SkillTargetKind::Key, "k", 0.2)},
                                                    kLessonSix, 360, rng).text;
        std::map<std::string, int> uses;
        const std::vector<std::string> typed = words(text);
        for (const std::string &word : typed) {
            ++uses[word];
        }
        for (const auto &[word, count] : uses) {
            assert(count * 12 <= static_cast<int>(typed.size()) + 12);  // no word is more than about 1 in 12
        }
    }
}

// The same seed gives the same drill, a new seed a new one.
void testExerciseIsReproducibleAndVaries() {
    const ExerciseGenerator generator;
    const std::vector<TargetAssessment> focus{focusOn(SkillTargetKind::Key, "d")};
    std::mt19937 a(5);
    std::mt19937 b(5);
    std::mt19937 c(6);
    const std::string first = generator.generate(focus, kLessonSix, 150, a).text;
    assert(first == generator.generate(focus, kLessonSix, 150, b).text);
    assert(first != generator.generate(focus, kLessonSix, 150, c).text);
}

// So few keys that no real word fits: the drill falls back to short key patterns, still only taught keys.
void testExerciseFallsBackToKeyPatternsWhenNoWordFits() {
    const ExerciseGenerator generator;
    const KeySet firstLesson = KeySet::fromKeys({"j", "f", "space"});
    std::mt19937 rng(4);
    const std::string text = generator.generate({focusOn(SkillTargetKind::Key, "j")}, firstLesson, 120, rng).text;
    assert(firstLesson.allowsText(text));
    assert(text.size() >= 100);
    assert(density(text, "j") > density(text, "f"));
}


// A lesson screen has room for its built-in passage, so a written passage is never longer than asked: full stops and
// the last word included.
void testPassageIsNeverLongerThanAsked() {
    const ExerciseGenerator generator;
    const KeySet withSentences = KeySet::fromKeys({"j", "f", "u", "r", "k", "d", "e", "i", "c", "g", "n", "t", "s", "l",
                                                   "o", "b", "a", "v", "h", "m", "comma", "period", "space"});
    for (unsigned seed = 0; seed < 40; ++seed) {
        std::mt19937 rng(seed);
        const std::vector<TargetAssessment> focus{focusOn(SkillTargetKind::Key, "k"), focusOn(SkillTargetKind::Key, ",")};
        for (const KeySet &keys : {withSentences, KeySet{}}) {
            const std::string text = generator.generate(focus, keys, 387, rng).text;
            assert(text.size() <= 387 && text.size() >= 340);
            assert(text.back() == '.' || !keys.allowsKey("."));
        }
    }
}

// A made-up pattern is a letter or two around the focus, so "d" + "ick" could spell something rude. It never does.
void testPatternsNeverSpellRudeWords() {
    const ExerciseGenerator generator;
    const KeySet keys = KeySet::fromKeys({"j", "f", "u", "r", "k", "d", "e", "i", "c", "g", "n", "o", "s", "h", "t",
                                          "space"});
    for (const char *run : {"ick", "uck", "ock", "hit"}) {
        for (unsigned seed = 0; seed < 40; ++seed) {
            std::mt19937 rng(seed);
            const std::string text = generator.generate({focusOn(SkillTargetKind::Trigram, run)}, keys, 300, rng).text;
            for (const std::string &word : words(text)) {
                assert(word != "dick" && word != "fuck" && word != "cock" && word != "shit");
            }
        }
    }
}

// A digit is practised in numbers ("38", "807"), not mixed into letters ("p8f8").
void testDigitsArePractisedAsNumbers() {
    const ExerciseGenerator generator;
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 rng(seed);
        const std::string text = generator.generate({focusOn(SkillTargetKind::Key, "8")}, KeySet{}, 300, rng).text;
        assert(text.find('8') != std::string::npos);
        for (std::string word : words(text)) {
            while (!word.empty() && (word.back() == '.' || word.back() == ',')) {
                word.pop_back();
            }
            if (word.find('8') != std::string::npos) {
                assert(std::all_of(word.begin(), word.end(), [](char c) { return c >= '0' && c <= '9'; }));
            }
        }
    }
}
// Once capitals and full stops are taught, a drill reads as sentences.
void testExerciseFormsSentencesOnceShiftAndPeriodAreTaught() {
    const ExerciseGenerator generator;
    const KeySet keys = KeySet::fromKeys({"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
                                          "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "space", "comma",
                                          "period", "shift"});
    std::mt19937 rng(8);
    const std::string text = generator.generate({focusOn(SkillTargetKind::Bigram, "th")}, keys, 200, rng).text;
    assert(keys.allowsText(text));
    assert(text.front() >= 'A' && text.front() <= 'Z');
    assert(text.back() == '.');
    assert(text.find(". ") != std::string::npos);
}

// A punctuation key in focus shows up in the drill.
void testExercisePractisesPunctuationInFocus() {
    const ExerciseGenerator generator;
    const KeySet keys = KeySet::fromKeys({"a", "s", "d", "f", "j", "k", "l", "e", "i", "r", "u", "t", "n", "o",
                                          "space", "comma"});
    std::mt19937 rng(9);
    const std::string text = generator.generate({focusOn(SkillTargetKind::Key, ",")}, keys, 200, rng).text;
    assert(keys.allowsText(text));
    assert(density(text, ",") > 0.02);
    assert(text.back() != ',');
}

// The learner is told what the drill works on and why.
void testExplanationNamesEachFocusAndItsReason() {
    TargetAssessment k = focusOn(SkillTargetKind::Key, "k");
    k.exposures = 120;
    k.errorRate = 0.18;
    k.excess = 0.12;
    k.weak = true;
    TargetAssessment th = focusOn(SkillTargetKind::Bigram, "th");
    th.exposures = 40;
    th.slowness = 1.7;
    th.slow = true;
    TargetAssessment d = focusOn(SkillTargetKind::Key, "d");
    SkillReport report;
    report.averageErrorRate = 0.06;
    const std::string text = typing::application::explainFocus({k, th, d}, report);
    assert(text.find("k") != std::string::npos && text.find("18%") != std::string::npos);
    assert(text.find("6%") != std::string::npos);
    assert(text.find("th") != std::string::npos && text.find("1.7") != std::string::npos);
    assert(text.find("new") != std::string::npos);

    // Signs that are not yet proof are named as what the drill checks, not as findings.
    TargetAssessment maybeSlow = focusOn(SkillTargetKind::Key, "p");
    maybeSlow.exposures = 4;
    maybeSlow.slowness = 3.0;
    TargetAssessment maybeWeak = focusOn(SkillTargetKind::Key, "o");
    maybeWeak.exposures = 30;
    maybeWeak.excess = 0.03;
    const std::string tentative = typing::application::explainFocus({maybeSlow, maybeWeak}, report);
    assert(tentative.find("may be pausing") != std::string::npos);
    assert(tentative.find("may be missing") != std::string::npos);
    assert(tentative.find("you miss it") == std::string::npos);

    // Both signs at once read as one sentence that says what the drill checks once.
    TargetAssessment both = focusOn(SkillTargetKind::Key, "p");
    both.exposures = 5;
    both.excess = 0.03;
    both.slowness = 9.4;
    const std::string doubled = typing::application::explainFocus({both}, report);
    const auto first = doubled.find("this drill checks");
    assert(first != std::string::npos && doubled.find("this drill checks", first + 1) == std::string::npos);
    assert(doubled.find("may be missing") != std::string::npos && doubled.find("pausing") != std::string::npos);
}

}  // namespace

// A lesson screen has a narrow column for its words, so it gets one short sentence: what the passage works on and the
// strongest finding behind it, never a line per target.
void testBriefExplanationIsOneShortSentence() {
    TargetAssessment k = focusOn(SkillTargetKind::Key, "k");
    k.exposures = 120;
    k.errorRate = 0.54;
    k.excess = 0.49;
    k.weak = true;
    TargetAssessment ck = focusOn(SkillTargetKind::Trigram, "ick");
    ck.exposures = 30;
    ck.errorRate = 0.6;
    ck.weak = true;
    TargetAssessment p = focusOn(SkillTargetKind::Key, "p");
    p.exposures = 40;
    p.slowness = 14.9;
    p.slow = true;
    SkillReport report;
    report.averageErrorRate = 0.05;
    using typing::application::explainFocusBriefly;
    const std::string weak = explainFocusBriefly({ck, k, p}, report);
    assert(weak.find('\n') == std::string::npos && weak.size() <= 120);
    assert(weak.find("\"ick\", k and p") != std::string::npos);
    assert(weak.find("60%") != std::string::npos);  // the first finding in focus order
    const std::string slow = explainFocusBriefly({p}, report);
    assert(slow.find("14.9") != std::string::npos && slow.size() <= 120);
    TargetAssessment fresh = focusOn(SkillTargetKind::Key, "d");
    const std::string none = explainFocusBriefly({fresh}, report);
    assert(none.find("d") != std::string::npos && none.find('%') == std::string::npos && none.size() <= 120);
}

int main() {
    testKeySetUnderstandsLessonKeyIdsAndCharacters();
    testEmptyKeySetAllowsEverything();
    testNoEvidenceMeansNotEnoughData();
    testAKeyAboveTheLearnersAverageRanksFirst();
    testLittleEvidenceIsShrunkTowardTheAverage();
    testASlowKeyIsFlaggedEvenWithoutErrors();
    testARunIsJudgedByWhatItAddsBeyondItsLastKey();
    testARunOfAKeyWeakEverywhereIsNotItsOwnWeakness();
    testMasteryNeedsCleanEvidenceAcrossSessions();
    testOnlyAllowedTargetsAreRankedAndUnseenAllowedKeysAreExplored();
    testWeakAndSlowVerdictsNeedCredibleEvidence();
    testASlowKeyIsNeverMastered();
    testARunOnThinEvidenceDoesNotOutrankASteadyWeakness();
    testFocusIsAWeightedDrawWithoutRepeats();
    testExerciseUsesOnlyAllowedKeys();
    testExerciseConcentratesOnItsFocus();
    testExerciseIsMadeOfVariedRealWords();
    testNoWordTakesOverThePassage();
    testExerciseIsReproducibleAndVaries();
    testExerciseFallsBackToKeyPatternsWhenNoWordFits();
    testPassageIsNeverLongerThanAsked();
    testPatternsNeverSpellRudeWords();
    testDigitsArePractisedAsNumbers();
    testExerciseFormsSentencesOnceShiftAndPeriodAreTaught();
    testExercisePractisesPunctuationInFocus();
    testExplanationNamesEachFocusAndItsReason();
    testBriefExplanationIsOneShortSentence();
    return 0;
}
