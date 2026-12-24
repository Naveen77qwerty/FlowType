#include "application/AdaptivePracticeGenerator.h"
#include "application/KeySet.h"
#include "application/PracticeContentPool.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <string>
#include <vector>

using typing::application::AdaptivePracticeGenerator;
using typing::application::PracticeContentPool;
using typing::domain::PracticeDifficulty;
using typing::domain::PracticePrompt;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::domain::UserProfile;

namespace {

std::vector<PracticePrompt> prompts() {
    return {
        {"a-and-f", "adaptive", PracticeDifficulty::Easy, "A small fox naps."},
        {"a-only", "adaptive", PracticeDifficulty::Easy, "A calm cat naps."},
        {"f-only", "adaptive", PracticeDifficulty::Easy, "Five soft fish."},
    };
}

void recordKeyError(UserProfile& profile, std::string key, std::size_t exposures,
                    std::size_t substitutions) {
    TestResult result;
    result.mode = SessionMode::Practice;
    result.keyErrors.push_back({std::move(key), exposures, substitutions, 0, 0});
    profile.addResult(std::move(result));
}

void testNoHistoryFallsBackToRegularPractice() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 42ULL);
    AdaptivePracticeGenerator generator(content);

    const auto drill = generator.recommend(UserProfile{}, {"f", "j"});
    assert(drill.has_value());
    assert(!drill->personalized);
    assert(drill->selectedWeakKeys.empty());
    assert(drill->prompt.id == "a-and-f" || drill->prompt.id == "a-only" ||
           drill->prompt.id == "f-only");
    assert(drill->explanation.find("regular practice") != std::string::npos);
}

void testUsesTopWeakKeysAndPreviouslyLearnedKeys() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 7ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "a", 10, 2);
    recordKeyError(profile, "f", 10, 4);

    const auto drill = generator.recommend(profile, {"s", "j"});
    assert(drill.has_value() && drill->personalized);
    assert(drill->prompt.id == "a-and-f");
    assert(drill->selectedWeakKeys.size() == 2);
    assert(drill->selectedWeakKeys[0] == "f");
    assert(drill->selectedWeakKeys[1] == "a");
    assert(drill->includedLearnedKeys == std::vector<std::string>{"s"});
    assert(drill->explanation.find("f") != std::string::npos);
}

void testOneWeakKeySelectsShortMatchingContent() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 11ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "f", 4, 2);

    const auto drill = generator.recommend(profile, {});
    assert(drill.has_value() && drill->personalized);
    assert(drill->selectedWeakKeys == std::vector<std::string>{"f"});
    assert(drill->prompt.text.size() <= 180);
    assert(drill->prompt.id == "f-only" || drill->prompt.id == "a-and-f");
}

void testLessonNamedPunctuationKeysMatchTheirTypedCharacter() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"punct", "adaptive", PracticeDifficulty::Easy,
                                     "A; small path."}},
        12ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "a", 4, 1);

    const auto drill = generator.recommend(profile, {"semicolon"});
    assert(drill.has_value());
    assert(drill->includedLearnedKeys == std::vector<std::string>{"semicolon"});
}

void testKeyIdsMatchCharactersNotWholeWords() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"words", "adaptive", PracticeDifficulty::Easy,
                                     "A table in the center, ok."}},
        14ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "a", 4, 1);

    // "tab" is inside "table" and "enter" inside "center", but neither key is typed; "shift" types nothing.
    const auto drill = generator.recommend(profile, {"tab", "enter", "shift", "comma", "period"});
    assert(drill.has_value());
    assert((drill->includedLearnedKeys == std::vector<std::string>{"comma", "period"}));
}

void testWeakKeyNamesAreReadableInTheExplanation() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"lines", "adaptive", PracticeDifficulty::Easy, "one\ntwo"}}, 15ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "\n", 4, 2);

    const auto drill = generator.recommend(profile, {});
    assert(drill.has_value() && drill->personalized);
    assert(drill->explanation.find('\n') == std::string::npos);
    assert(drill->explanation.find("enter") != std::string::npos);
}

void testRepeatedRecommendationsAvoidReuseUntilCandidatesAreExhausted() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 13ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "a", 10, 2);

    const auto first = generator.recommend(profile, {});
    const auto second = generator.recommend(profile, {});
    assert(first.has_value() && second.has_value());
    assert(first->prompt.id != second->prompt.id);
    assert(first->prompt.id != "f-only");
    assert(second->prompt.id != "f-only");
}

void testUnavailableMatchingContentReturnsNoDrill() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"plain", "adaptive", PracticeDifficulty::Easy,
                                     "The calm day is mild."}},
        17ULL);
    AdaptivePracticeGenerator generator(content);
    UserProfile profile;
    recordKeyError(profile, "q", 5, 3);

    assert(!generator.recommend(profile, {}).has_value());
}

void testNoContentAlsoReturnsNoFallback() {
    auto content = std::make_shared<PracticeContentPool>(std::vector<PracticePrompt>{}, 19ULL);
    AdaptivePracticeGenerator generator(content);
    const auto drill = generator.recommend(UserProfile{}, {});
    assert(!drill.has_value());
}

}  // namespace

/// A learner whose skill model shows "k" missed far more than the rest, over three sessions.
UserProfile learnerWeakOnK() {
    UserProfile profile;
    typing::domain::AttemptObservations seen;
    seen.keys = {{"j", 40, 1, 0, 0.0, 0}, {"f", 40, 1, 0, 0.0, 0}, {"d", 40, 1, 0, 0.0, 0}, {"e", 40, 1, 0, 0.0, 0},
                 {"i", 40, 1, 0, 0.0, 0}, {"n", 40, 1, 0, 0.0, 0}, {"k", 40, 10, 0, 0.0, 0}, {"space", 40, 0, 0, 0.0, 0}};
    for (int i = 0; i < 3; ++i) {
        profile.skills().record(seen);
    }
    return profile;
}

double share(const std::string &text, char c) {
    return static_cast<double>(std::count(text.begin(), text.end(), c)) / static_cast<double>(text.size());
}

// Once the skill model has enough evidence, the drill is written for the learner: its focus is their weakness, it
// says why, and it uses only keys they know.
void testSkillModelGivesAGeneratedDrillAroundTheWeakness() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 23ULL);
    typing::application::AdaptivePracticeConfig config;
    config.seed = 5;
    AdaptivePracticeGenerator generator(content, config);
    const std::vector<std::string> learned{"j", "f", "u", "r", "k", "d", "e", "i", "c", "g", "n", "space"};

    const auto drill = generator.recommend(learnerWeakOnK(), learned);
    assert(drill.has_value() && drill->personalized);
    assert(std::find(drill->selectedWeakKeys.begin(), drill->selectedWeakKeys.end(), "k") !=
           drill->selectedWeakKeys.end());
    assert(drill->explanation.find("k") != std::string::npos);
    assert(typing::application::KeySet::fromKeys(learned).allowsText(drill->prompt.text));
    assert(share(drill->prompt.text, 'k') > 0.06);  // "k" is about 1% of ordinary English
    assert(drill->prompt.text.size() <= 200);
    assert(drill->prompt.id.rfind("personalized", 0) == 0);
    // Each focus target comes with its evidence and a tip on how to work on it.
    assert(drill->focus.size() == drill->selectedWeakKeys.size());
    assert(drill->insights.size() == drill->selectedWeakKeys.size());
    const auto k = std::find_if(drill->insights.begin(), drill->insights.end(),
                                [](const typing::application::FocusInsight &insight) { return insight.target == "k"; });
    assert(k != drill->insights.end());
    assert(k->finding.find("%") != std::string::npos && k->tip.find("right middle finger") != std::string::npos);
}

// The same seed writes the same drill; the next request writes a fresh one.
void testGeneratedDrillsAreSeededAndFresh() {
    auto content = std::make_shared<PracticeContentPool>(prompts(), 29ULL);
    typing::application::AdaptivePracticeConfig config;
    config.seed = 9;
    AdaptivePracticeGenerator first(content, config);
    AdaptivePracticeGenerator second(content, config);
    const UserProfile learner = learnerWeakOnK();
    const auto a = first.recommend(learner, {});
    assert(a->prompt.text == second.recommend(learner, {})->prompt.text);
    assert(a->prompt.text != first.recommend(learner, {})->prompt.text);
}

int main() {
    testNoHistoryFallsBackToRegularPractice();
    testUsesTopWeakKeysAndPreviouslyLearnedKeys();
    testOneWeakKeySelectsShortMatchingContent();
    testLessonNamedPunctuationKeysMatchTheirTypedCharacter();
    testKeyIdsMatchCharactersNotWholeWords();
    testWeakKeyNamesAreReadableInTheExplanation();
    testRepeatedRecommendationsAvoidReuseUntilCandidatesAreExhausted();
    testUnavailableMatchingContentReturnsNoDrill();
    testNoContentAlsoReturnsNoFallback();
    testSkillModelGivesAGeneratedDrillAroundTheWeakness();
    testGeneratedDrillsAreSeededAndFresh();
    return 0;
}
