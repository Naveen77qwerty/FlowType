#include "application/PracticeContentPool.h"

#include <cassert>
#include <string>
#include <unordered_set>
#include <vector>

using typing::application::PracticeContentPool;
using typing::application::PracticeFilter;
using typing::domain::PracticeDifficulty;
using typing::domain::PracticePrompt;

namespace {

std::vector<PracticePrompt> samplePrompts() {
    return {
        {"p1", "everyday", PracticeDifficulty::Easy, "Prompt one."},
        {"p2", "everyday", PracticeDifficulty::Medium, "Prompt two."},
        {"p3", "nature", PracticeDifficulty::Easy, "Prompt three."},
        {"p4", "nature", PracticeDifficulty::Hard, "Prompt four."},
        {"p5", "technology", PracticeDifficulty::Medium, "Prompt five."},
    };
}

void testDeterministicSeeding() {
    PracticeContentPool poolA(samplePrompts(), 42ULL);
    PracticeContentPool poolB(samplePrompts(), 42ULL);

    for (int i = 0; i < 10; ++i) {
        const auto a = poolA.nextPrompt();
        const auto b = poolB.nextPrompt();
        assert(a.has_value() && b.has_value());
        assert(a->id == b->id);
    }
}

void testPoolExhaustionAndNoImmediateRepeat() {
    // Use a 2-item pool across 40 draws to verify:
    // 1. Every cycle of 2 draws covers both items without repeating.
    // 2. Across cycle boundaries, the last item of cycle k is never the first item of cycle k+1.
    std::vector<PracticePrompt> twoItems = {
        {"a", "everyday", PracticeDifficulty::Easy, "Alpha"},
        {"b", "everyday", PracticeDifficulty::Easy, "Beta"},
    };
    PracticeContentPool pool(twoItems, 12345ULL);

    std::string previousId;
    for (int cycle = 0; cycle < 20; ++cycle) {
        std::unordered_set<std::string> seenInCycle;
        for (int i = 0; i < 2; ++i) {
            const auto next = pool.nextPrompt();
            assert(next.has_value());
            assert(next->id != previousId);
            assert(seenInCycle.insert(next->id).second);
            previousId = next->id;
        }
        assert(seenInCycle.size() == 2);
    }
}

void testCategoryAndDifficultyFiltering() {
    PracticeContentPool pool(samplePrompts(), 99ULL);

    const auto cats = pool.categories();
    assert(cats.size() == 3);

    PracticeFilter natureFilter;
    natureFilter.category = "nature";

    std::unordered_set<std::string> seenNature;
    for (int i = 0; i < 2; ++i) {
        const auto p = pool.nextPrompt(natureFilter);
        assert(p.has_value());
        assert(p->category == "nature");
        assert(seenNature.insert(p->id).second);
    }
    assert(seenNature.size() == 2);

    // Combined filter matching a single prompt repeats gracefully.
    PracticeFilter singleFilter;
    singleFilter.category = "nature";
    singleFilter.difficulty = PracticeDifficulty::Hard;
    for (int i = 0; i < 3; ++i) {
        const auto p = pool.nextPrompt(singleFilter);
        assert(p.has_value());
        assert(p->id == "p4");
    }

    // Filter matching nothing returns std::nullopt.
    PracticeFilter emptyFilter;
    emptyFilter.category = "technology";
    emptyFilter.difficulty = PracticeDifficulty::Hard;
    assert(!pool.nextPrompt(emptyFilter).has_value());
}

}  // namespace

int main() {
    testDeterministicSeeding();
    testPoolExhaustionAndNoImmediateRepeat();
    testCategoryAndDifficultyFiltering();
    return 0;
}
