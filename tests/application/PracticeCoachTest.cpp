#include "application/KeyboardLayout.h"
#include "application/PracticeCoach.h"
#include "domain/UserProfile.h"

#include <cassert>
#include <map>
#include <string>
#include <vector>

using typing::application::coachFocus;
using typing::application::commonSlips;
using typing::application::describeOutcome;
using typing::application::describeRun;
using typing::application::FocusInsight;
using typing::application::KeyboardLayout;
using typing::application::SkillReport;
using typing::application::TargetAssessment;
using typing::domain::AttemptObservations;
using typing::domain::SkillTargetKind;
using typing::domain::TestResult;
using typing::domain::UserProfile;

namespace {

bool has(const std::string &text, const std::string &part) { return text.find(part) != std::string::npos; }

TargetAssessment weakKey(const std::string &key, double rate) {
    TargetAssessment target;
    target.kind = SkillTargetKind::Key;
    target.target = key;
    target.exposures = 60;
    target.errorRate = rate;
    target.baselineRate = 0.05;
    target.excess = rate - 0.05;
    target.weak = true;
    return target;
}

TargetAssessment slowKey(const std::string &key, double slowness) {
    TargetAssessment target;
    target.kind = SkillTargetKind::Key;
    target.target = key;
    target.exposures = 60;
    target.errorRate = 0.04;
    target.baselineRate = 0.05;
    target.slowness = slowness;
    target.slow = true;
    return target;
}

TargetAssessment weakRun(const std::string &run) {
    TargetAssessment target;
    target.kind = run.size() == 2 ? SkillTargetKind::Bigram : SkillTargetKind::Trigram;
    target.target = run;
    target.exposures = 40;
    target.errorRate = 0.3;
    target.baselineRate = 0.06;
    target.excess = 0.24;
    target.weak = true;
    return target;
}

SkillReport report() {
    SkillReport result;
    result.averageErrorRate = 0.05;
    result.sufficientData = true;
    return result;
}

FocusInsight only(const TargetAssessment &target, const std::map<std::string, std::string> &slips = {}) {
    const std::vector<FocusInsight> insights = coachFocus({target}, report(), slips, KeyboardLayout::usQwerty());
    assert(insights.size() == 1);
    return insights.front();
}

// The key typed most often in place of another, over the recent results, when one stands out.
void testCommonSlipNamesTheKeyTypedInstead() {
    UserProfile profile;
    for (int i = 0; i < 2; ++i) {
        TestResult result;
        result.keyErrors.push_back({"k", 20, 2, 0, 0, {{"j", 2, 0}}});
        result.keyErrors.push_back({"d", 20, 2, 0, 0, {{"s", 1, 0}, {"f", 1, 0}}});
        profile.addResult(result);
    }
    TestResult once;
    once.keyErrors.push_back({"e", 20, 1, 0, 0, {{"r", 1, 0}}});
    profile.addResult(once);
    const auto slips = commonSlips(profile);
    assert(slips.at("k") == "j");
    assert(slips.count("d") == 0);  // split evenly between s and f: neither stands out
    assert(slips.count("e") == 0);  // a single slip is not a habit
}

void testNeighbourSlipSaysWhichSideAndWhichFinger() {
    const FocusInsight insight = only(weakKey("k", 0.54), {{"k", "j"}});
    assert(insight.target == "k");
    assert(has(insight.finding, "54%") && has(insight.finding, "5%"));
    assert(has(insight.tip, "hit j") && has(insight.tip, "left") && has(insight.tip, "right middle finger"));
}

void testSameFingerSlipSaysWhichWay() {
    const FocusInsight insight = only(weakKey("e", 0.3), {{"e", "d"}});
    assert(has(insight.tip, "hit d") && has(insight.tip, "same finger") && has(insight.tip, "up"));
}

void testMirrorSlipNamesTheOtherHand() {
    const FocusInsight insight = only(weakKey("k", 0.3), {{"k", "d"}});
    assert(has(insight.tip, "hit d") && has(insight.tip, "other hand"));
}

void testRowTipsWithoutASlip() {
    assert(has(only(weakKey("f", 0.3)).tip, "home row") && has(only(weakKey("f", 0.3)).tip, "left index finger"));
    assert(has(only(weakKey("p", 0.3)).tip, "up"));
    assert(has(only(weakKey("m", 0.3)).tip, "down"));
    assert(has(only(weakKey("4", 0.3)).tip, "two rows up"));
    assert(has(only(weakKey("space", 0.3)).tip, "thumb"));
    assert(only(weakKey("space", 0.3)).target == "space");
    assert(only(weakKey(",", 0.3)).target == "comma");
}

void testSlowKeyFindingAndTip() {
    const FocusInsight insight = only(slowKey("p", 2.4));
    assert(has(insight.finding, "2.4\xC3\x97"));  // 2.4×
    assert(has(insight.tip, "right pinky"));
}

void testRunTipsFollowTheFingers() {
    assert(has(only(weakRun("ed")).tip, "both use your left middle finger"));
    assert(has(only(weakRun("th")).tip, "switches hands"));
    assert(has(only(weakRun("as")).tip, "both on your left hand"));
    assert(has(only(weakRun("ll")).tip, "double letter"));
    assert(has(only(weakRun("ick")).tip, "\"ck\""));  // a triple is coached on its last step
    const FocusInsight run = only(weakRun("ck"));
    assert(run.target == "\"ck\"" && has(run.finding, "30%") && has(run.finding, "k alone"));
}

void testUnsureAndKnownTargetsSaySo() {
    TargetAssessment maybe = weakKey("q", 0.12);
    maybe.weak = false;
    maybe.excess = 0.07;
    assert(has(only(maybe).finding, "checks"));
    TargetAssessment known = weakKey("a", 0.02);
    known.weak = false;
    known.excess = -0.03;
    known.mastered = true;
    assert(has(only(known).finding, "review"));
}

void testInsightsStayShort() {
    for (const TargetAssessment &target : {weakKey("k", 0.54), slowKey("p", 12.4), weakRun("ick"), weakRun("th"),
                                           weakKey("space", 0.2), weakKey(";", 0.4)}) {
        TargetAssessment both = target;
        both.slow = true;
        both.slowness = 3.1;
        both.corrected = 40;
        for (const TargetAssessment &variant : {target, both}) {
            for (const auto &slips : {std::map<std::string, std::string>{}, std::map<std::string, std::string>{{"k", "j"}}}) {
                const FocusInsight insight = only(variant, slips);
                assert(!insight.finding.empty() && insight.finding.size() <= 60);
                assert(!insight.tip.empty() && insight.tip.size() <= 150);
            }
        }
    }
}

// Each insight has a label of a few words, for a chip beside the target: the one number that made it a focus.
void testLabelsNameTheEvidenceInAFewWords() {
    assert(only(weakKey("k", 0.54)).label == "missed 54%");
    assert(only(weakRun("ck")).label == "slips 30%");
    assert(only(slowKey("p", 2.4)).label == "2.4\xC3\x97 pause");
    TargetAssessment maybe = weakKey("q", 0.12);
    maybe.weak = false;
    maybe.excess = 0.07;
    assert(only(maybe).label == "a check");
    TargetAssessment known = weakKey("a", 0.02);
    known.weak = false;
    known.mastered = true;
    assert(only(known).label == "review");
    for (const TargetAssessment &target : {weakKey("k", 0.54), slowKey("p", 12.4), weakRun("ick"), maybe, known}) {
        assert(!only(target).label.empty() && only(target).label.size() <= 12);
    }
}

// After a drill, each focus target is compared with how it stood before.
void testOutcomeComparesTheDrillWithBefore() {
    AttemptObservations seen;
    seen.medianLatencyMs = 200.0;
    seen.keys = {{"k", 14, 2, 1, 2400.0, 12}, {"p", 10, 0, 0, 2600.0, 10}};
    seen.bigrams = {{"ck", 8, 0, 0, 0.0, 0}};
    assert(describeOutcome(weakKey("k", 0.54), seen) == "k: missed 2 of 14 (14%), was 54%");
    assert(describeOutcome(slowKey("p", 2.4), seen) == "p: pause 1.3\xC3\x97 usual, was 2.4\xC3\x97");
    assert(describeOutcome(weakRun("ck"), seen) == "\"ck\": no slips in 8, was 30%");
    assert(describeOutcome(weakKey("z", 0.4), seen).empty());  // not typed in this drill
}

// The same outcome in a few words, for the target's chip: before, then this drill.
void testOutcomeLabelsFitAChip() {
    AttemptObservations seen;
    seen.medianLatencyMs = 200.0;
    seen.keys = {{"k", 14, 2, 1, 2400.0, 12}, {"p", 10, 0, 0, 2600.0, 10}};
    seen.bigrams = {{"ck", 8, 0, 0, 0.0, 0}};
    assert(outcomeLabel(weakKey("k", 0.54), seen) == "54% \xE2\x86\x92 14%");  // 54% → 14%
    assert(outcomeLabel(slowKey("p", 2.4), seen) == "2.4\xC3\x97 \xE2\x86\x92 1.3\xC3\x97");
    assert(outcomeLabel(weakRun("ck"), seen) == "30% \xE2\x86\x92 0%");
    assert(outcomeLabel(weakKey("z", 0.4), seen).empty());
}

// Any finished passage names the key missed most and the key paused on longest, when one stands out.
void testRunSummaryNamesWhatStoodOut() {
    AttemptObservations seen;
    seen.medianLatencyMs = 200.0;
    seen.keys = {{"k", 12, 3, 1, 2000.0, 9}, {"p", 6, 0, 0, 2400.0, 6}, {"a", 30, 1, 0, 6000.0, 29},
                 {"space", 20, 0, 0, 3800.0, 20}};
    assert(describeRun(seen) == "Most missed: k (3 of 12) \xC2\xB7 longest pause: p (2.0\xC3\x97 usual)");
    seen.keys = {{"a", 30, 1, 0, 6000.0, 29}, {"s", 30, 0, 0, 6000.0, 30}};
    assert(describeRun(seen).empty());  // one slip and an even pace: nothing stands out
}

}  // namespace

int main() {
    testCommonSlipNamesTheKeyTypedInstead();
    testNeighbourSlipSaysWhichSideAndWhichFinger();
    testSameFingerSlipSaysWhichWay();
    testMirrorSlipNamesTheOtherHand();
    testRowTipsWithoutASlip();
    testSlowKeyFindingAndTip();
    testRunTipsFollowTheFingers();
    testUnsureAndKnownTargetsSaySo();
    testLabelsNameTheEvidenceInAFewWords();
    testInsightsStayShort();
    testOutcomeComparesTheDrillWithBefore();
    testOutcomeLabelsFitAChip();
    testRunSummaryNamesWhatStoodOut();
    return 0;
}
