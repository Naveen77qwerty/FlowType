#include "domain/SkillModel.h"

#include <cassert>
#include <cmath>
#include <string>

using typing::domain::AttemptObservations;
using typing::domain::KeyErrorSummary;
using typing::domain::SkillModel;
using typing::domain::SkillTargetKind;
using typing::domain::TargetObservation;
using typing::domain::TargetSkill;

namespace {

bool near(double actual, double expected, double tolerance = 1e-6) {
    return std::abs(actual - expected) <= tolerance;
}

AttemptObservations keysOnly(std::vector<TargetObservation> keys) {
    AttemptObservations seen;
    seen.keys = std::move(keys);
    return seen;
}

double recentRate(const TargetSkill &skill) { return skill.recentErrors / skill.recentExposures; }
double longRate(const TargetSkill &skill) { return skill.longErrors / skill.longExposures; }

// One session adds its evidence to each target, keeping keys, pairs and triples apart.
void testRecordAddsEvidencePerTargetAndCountsSessions() {
    AttemptObservations seen;
    seen.keys = {{"e", 10, 2, 1, 2000.0, 8}, {"space", 3, 0, 0, 600.0, 3}};
    seen.bigrams = {{"th", 4, 1, 0, 0.0, 0}};
    seen.trigrams = {{"the", 3, 1, 1, 0.0, 0}};
    SkillModel model;
    assert(model.empty());
    model.record(seen);

    assert(!model.empty());
    assert(model.sessions() == 1);
    const TargetSkill *e = model.find(SkillTargetKind::Key, "e");
    assert(e && e->exposures == 10 && e->errors == 2 && e->corrected == 1);
    assert(near(recentRate(*e), 0.2) && near(longRate(*e), 0.2));
    assert(near(e->latencyMs, 250.0));
    assert(e->lastSession == 1);
    assert(model.find(SkillTargetKind::Bigram, "th")->errors == 1);
    assert(model.find(SkillTargetKind::Trigram, "the")->corrected == 1);
    assert(model.find(SkillTargetKind::Key, "th") == nullptr);
    assert(model.find(SkillTargetKind::Bigram, "e") == nullptr);
}

// Old mistakes fade: the recent rate forgets within a few dozen presses, the long-term rate far more slowly, so the
// gap between them shows the trend.
void testRecentEvidenceForgetsFasterThanLongTerm() {
    SkillModel model;
    model.record(keysOnly({{"e", 40, 20, 0, 0.0, 0}}));
    for (int session = 0; session < 3; ++session) {
        model.record(keysOnly({{"e", 40, 0, 0, 0.0, 0}}));
    }
    const TargetSkill &e = *model.find(SkillTargetKind::Key, "e");
    assert(e.exposures == 160 && e.errors == 20);
    assert(recentRate(e) < 0.05);
    assert(longRate(e) > 0.08);
    assert(recentRate(e) < longRate(e));
}

// A busy session outweighs a sparse one: evidence is weighed per press, not per session.
void testEvidenceIsWeighedByExposures() {
    SkillModel model;
    model.record(keysOnly({{"k", 50, 10, 0, 0.0, 0}}));
    model.record(keysOnly({{"k", 2, 0, 0, 0.0, 0}}));
    assert(recentRate(*model.find(SkillTargetKind::Key, "k")) > 0.15);
}

// The pause before a key follows recent timed presses, newer ones weighing more.
void testLatencyFollowsRecentTimedPresses() {
    SkillModel model;
    model.record(keysOnly({{"k", 10, 0, 0, 4000.0, 10}}));  // 400 ms each
    model.record(keysOnly({{"k", 10, 0, 0, 2000.0, 10}}));  // 200 ms each
    const TargetSkill &k = *model.find(SkillTargetKind::Key, "k");
    assert(k.latencyMs > 200.0 && k.latencyMs < 300.0);
    model.record(keysOnly({{"k", 10, 3, 0, 0.0, 0}}));  // no timed presses: the pause estimate stays
    assert(near(model.find(SkillTargetKind::Key, "k")->latencyMs, k.latencyMs));
}

// Mastery needs clean sessions in a row; a session with too little evidence neither helps nor hurts, and a bad one
// starts the count again.
void testCleanSessionsCountUpAndResetOnABadSession() {
    SkillModel model;
    const auto clean = [&model] { return model.find(SkillTargetKind::Key, "e")->cleanSessions; };
    model.record(keysOnly({{"e", 20, 0, 0, 0.0, 0}}));
    assert(clean() == 1);
    model.record(keysOnly({{"e", 20, 1, 0, 0.0, 0}}));  // 5%: still clean
    assert(clean() == 2);
    model.record(keysOnly({{"e", 2, 0, 0, 0.0, 0}}));  // too few presses to judge
    assert(clean() == 2);
    model.record(keysOnly({{"e", 20, 3, 0, 0.0, 0}}));
    assert(clean() == 0);
    model.record(keysOnly({{"e", 20, 0, 0, 0.0, 0}}));
    model.record(keysOnly({{"e", 1, 1, 0, 0.0, 0}}));  // an error on a rare showing still counts against it
    assert(clean() == 0);
}

// Each target remembers the last session it appeared in, so stale ones can come back for review.
void testTargetsRememberTheLastSessionTheyAppearedIn() {
    SkillModel model;
    model.record(keysOnly({{"a", 5, 0, 0, 0.0, 0}, {"b", 5, 0, 0, 0.0, 0}}));
    model.record(keysOnly({{"a", 5, 0, 0, 0.0, 0}}));
    assert(model.find(SkillTargetKind::Key, "a")->lastSession == 2);
    assert(model.find(SkillTargetKind::Key, "b")->lastSession == 1);
}

// The model stays a bounded size: when it would grow past capacity the pairs and triples with the least evidence go,
// never a key.
void testModelStaysBoundedAndKeepsKeysAndWellObservedRuns() {
    AttemptObservations seen;
    seen.keys = {{"a", 1, 0, 0, 0.0, 0}};
    seen.trigrams.push_back({"zzz", 30, 3, 0, 0.0, 0});
    for (char first = 'a'; first <= 'z'; ++first) {
        for (char second = 'a'; second <= 'z'; ++second) {
            seen.trigrams.push_back({std::string{first, second, 'q'}, 1, 0, 0, 0.0, 0});
        }
    }
    SkillModel model;
    model.record(seen);
    assert(model.targets().size() <= SkillModel::kCapacity);
    assert(model.find(SkillTargetKind::Key, "a") != nullptr);
    assert(model.find(SkillTargetKind::Trigram, "zzz") != nullptr);
}

// Saved results from before this model existed hold per-key counts without timing; they seed the model, one session
// each.
void testSavedKeyErrorsSeedTheModel() {
    KeyErrorSummary a;
    a.expectedKey = "a";
    a.exposures = 10;
    a.substitutions = 3;
    a.misses = 1;
    a.correctedMistakes = 2;
    KeyErrorSummary b;
    b.expectedKey = "b";
    b.exposures = 2;
    b.substitutions = 5;  // several wrong tries at one spot: never more errors than showings
    SkillModel model;
    model.recordKeyErrors({a, b});
    assert(model.sessions() == 1);
    const TargetSkill &seeded = *model.find(SkillTargetKind::Key, "a");
    assert(seeded.exposures == 10 && seeded.errors == 4 && seeded.corrected == 2 && seeded.timedWeight == 0.0);
    assert(model.find(SkillTargetKind::Key, "b")->errors == 2);
    assert(model.find(SkillTargetKind::Bigram, "a") == nullptr);
}

// A saved model comes back exactly as it was.
void testRestoreRebuildsASavedModel() {
    SkillModel model;
    model.record(keysOnly({{"e", 10, 2, 1, 2000.0, 8}}));
    const SkillModel copy = SkillModel::restore(model.targets(), model.sessions());
    assert(copy.sessions() == 1);
    const TargetSkill &e = *copy.find(SkillTargetKind::Key, "e");
    assert(e.errors == 2 && near(e.latencyMs, 250.0) && near(recentRate(e), 0.2));
}

}  // namespace

int main() {
    testRecordAddsEvidencePerTargetAndCountsSessions();
    testRecentEvidenceForgetsFasterThanLongTerm();
    testEvidenceIsWeighedByExposures();
    testLatencyFollowsRecentTimedPresses();
    testCleanSessionsCountUpAndResetOnABadSession();
    testTargetsRememberTheLastSessionTheyAppearedIn();
    testModelStaysBoundedAndKeepsKeysAndWellObservedRuns();
    testSavedKeyErrorsSeedTheModel();
    testRestoreRebuildsASavedModel();
    return 0;
}
