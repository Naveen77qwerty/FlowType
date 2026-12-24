#include "application/SkillAssessor.h"

#include "application/Utf8.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace typing::application {

namespace {

using domain::SkillTargetKind;
using domain::TargetSkill;

/// Error rates are never treated as exactly zero, so a clean record still carries some uncertainty.
constexpr double kRateFloor = 0.01;
/// Typed presses needed before personalized practice has anything to go on.
constexpr double kSufficientPresses = 30.0;

/// The weighted median of (value, weight) pairs: the usual pause, unmoved by a few very slow keys.
double weightedMedian(std::vector<std::pair<double, double>> values) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    double total = 0.0;
    for (const auto &[value, weight] : values) {
        total += weight;
    }
    double running = 0.0;
    for (const auto &[value, weight] : values) {
        running += weight;
        if (running >= total / 2.0) {
            return value;
        }
    }
    return values.back().first;
}

/// The last `count` characters of a UTF-8 run of letters, or "" when it is shorter.
std::string tail(const std::string &run, std::size_t count) {
    const std::u32string letters = fromUtf8(run);
    if (letters.size() < count) {
        return {};
    }
    std::string result;
    for (std::size_t i = letters.size() - count; i < letters.size(); ++i) {
        result += toUtf8(letters[i]);
    }
    return result;
}

/// Estimates one target against its baseline: `baselineRate` and `baselineLatencyMs` are what it is compared with.
/// Its priority and weak verdict are left to conclude(), since a key's excess may still be explained by its pairs.
TargetAssessment estimate(const TargetSkill &skill, std::size_t sessions, double baselineRate, double baselineLatencyMs,
                          const AssessmentConfig &config) {
    TargetAssessment result;
    result.kind = skill.kind;
    result.target = skill.target;
    result.exposures = skill.exposures;
    result.corrected = skill.corrected;
    result.baselineRate = baselineRate;

    const double prior = config.priorStrength;
    result.errorRate = (skill.recentErrors + prior * baselineRate) / (skill.recentExposures + prior);
    result.longTermRate = (skill.longErrors + prior * baselineRate) / (skill.longExposures + prior);
    result.excess = result.errorRate - baselineRate;

    const double unseenSessions = static_cast<double>(sessions - std::min(sessions, skill.lastSession));
    const double evidence = (skill.recentExposures + prior) / (1.0 + unseenSessions / config.staleSessions);
    const double rate = std::max(result.errorRate, kRateFloor);
    result.standardError = std::sqrt(rate * (1.0 - rate) / evidence);
    if (skill.kind == SkillTargetKind::Key) {
        result.uncertainty = config.exploration * result.standardError;
    }

    if (baselineLatencyMs > 0.0 && skill.timedWeight > 0.0) {
        const double strength = config.latencyPriorStrength;
        const double latency =
            (skill.latencyMs * skill.timedWeight + baselineLatencyMs * strength) / (skill.timedWeight + strength);
        result.slowness = latency / baselineLatencyMs;
    }
    result.slow = result.slowness >= kReportedSlowness && skill.timedWeight >= kSlowEvidence;
    result.mastered = !result.slow && skill.exposures >= config.masteryExposures &&
                      skill.cleanSessions >= config.masteryCleanSessions &&
                      result.errorRate + result.uncertainty <= config.masteryErrorRate;
    return result;
}

/// The weak verdict and the priority, once the excess is final.
void conclude(TargetAssessment &item, const AssessmentConfig &config) {
    item.weak = item.excess >= kReportedExcess && item.excess >= kWeakConfidence * item.standardError;
    const double caution = item.kind == SkillTargetKind::Key ? 0.0 : config.runCaution * item.standardError;
    item.priority = std::max(0.0, item.excess - caution) + item.uncertainty +
                    config.slownessWeight * std::max(0.0, std::log(item.slowness));
    if (item.mastered) {
        item.priority *= config.masteredWeight;
    }
}

/// A target's estimated rate and pause, for the runs that build on it.
struct Estimate {
    double rate = 0.0;
    double latencyMs = 0.0;
};

}  // namespace

SkillReport assessSkills(const domain::SkillModel &model, const KeySet &allowed, const AssessmentConfig &config) {
    SkillReport report;
    double errors = 0.0;
    double presses = 0.0;
    std::vector<std::pair<double, double>> latencies;
    for (const TargetSkill &skill : model.targets()) {
        if (skill.kind != SkillTargetKind::Key) {
            continue;
        }
        errors += skill.longErrors;
        presses += skill.longExposures;
        if (skill.timedWeight > 0.0) {
            latencies.emplace_back(skill.latencyMs, skill.timedWeight);
        }
    }
    if (presses <= 0.0) {
        return report;
    }
    report.averageErrorRate = std::max(errors / presses, kRateFloor);
    report.typicalLatencyMs = weightedMedian(std::move(latencies));
    report.sufficientData = presses >= kSufficientPresses;

    // Keys against the learner's average, then pairs against their last key, then triples against their last pair:
    // each target is charged only with the errors it adds.
    const std::size_t sessions = model.sessions();
    std::map<std::string, TargetAssessment> keys;
    for (const TargetSkill &skill : model.targets()) {
        if (skill.kind == SkillTargetKind::Key) {
            keys[skill.target] = estimate(skill, sessions, report.averageErrorRate, report.typicalLatencyMs, config);
        }
    }
    const auto keyEstimate = [&](const std::string &run) {
        const auto found = keys.find(tail(run, 1));
        return found == keys.end() ? Estimate{report.averageErrorRate, report.typicalLatencyMs}
                                   : Estimate{found->second.errorRate, report.typicalLatencyMs * found->second.slowness};
    };
    // A run is compared with its parent (last key, or last pair) in every other context, so the run's own slips do
    // not raise the bar it is measured against. Lifetime counts keep the two on the same footing: a run's presses are
    // a subset of its parent's. With little seen elsewhere, the parent elsewhere is assumed to be like the parent
    // overall: a key weak everywhere does not make each of its runs look like a weakness of its own.
    const auto otherContexts = [&](const TargetSkill &run, SkillTargetKind parentKind, std::size_t parentLength,
                                   double fallback) {
        const TargetSkill *parent = model.find(parentKind, tail(run.target, parentLength));
        if (parent == nullptr) {
            return fallback;
        }
        const double overall = (static_cast<double>(parent->errors) + config.priorStrength * fallback) /
                               (static_cast<double>(parent->exposures) + config.priorStrength);
        const double presses = static_cast<double>(parent->exposures - std::min(run.exposures, parent->exposures));
        const double errors = static_cast<double>(parent->errors - std::min(run.errors, parent->errors));
        return (errors + config.contextPriorStrength * overall) / (presses + config.contextPriorStrength);
    };
    std::map<std::string, TargetAssessment> pairs;
    std::map<std::string, double> pairLatencyMs;
    for (const TargetSkill &skill : model.targets()) {
        if (skill.kind == SkillTargetKind::Bigram) {
            const Estimate last = keyEstimate(skill.target);
            const double baseline = otherContexts(skill, SkillTargetKind::Key, 1, report.averageErrorRate);
            TargetAssessment item = estimate(skill, sessions, baseline, last.latencyMs, config);
            pairLatencyMs[skill.target] = last.latencyMs * item.slowness;
            pairs[skill.target] = std::move(item);
        }
    }
    for (auto &[name, pair] : pairs) {
        conclude(pair, config);
    }
    // "t" and "h" may be fine alone and "th" hard: then the errors on "h" after "t" are the pair's, not the key's.
    // A key is judged on its other contexts once a pair ending in it is credibly weak. (Only credible pairs: every
    // pair's excess is noisy, and taking out the ones that merely look bad would wipe out real key weaknesses.)
    std::map<std::string, std::pair<double, double>> explained;  // key -> (share of presses, share times rate)
    for (const auto &[name, pair] : pairs) {
        const auto key = keys.find(tail(name, 1));
        if (pair.weak && pair.exposures >= config.minimumRunExposures && key != keys.end() &&
            key->second.exposures > 0) {
            const double share = static_cast<double>(pair.exposures) / static_cast<double>(key->second.exposures);
            explained[key->first].first += share;
            explained[key->first].second += share * pair.errorRate;
        }
    }
    for (const auto &[name, part] : explained) {
        TargetAssessment &key = keys[name];
        const double share = std::min(part.first, 0.9);
        const double others = std::max(0.0, (key.errorRate - std::min(part.second, key.errorRate)) / (1.0 - share));
        key.excess = std::min(key.excess, others - key.baselineRate);
    }
    for (auto &[name, key] : keys) {
        if (allowed.allowsKey(name)) {
            conclude(key, config);
            report.ranked.push_back(key);
        }
    }
    for (auto &[name, pair] : pairs) {
        if (pair.exposures >= config.minimumRunExposures && allowed.allowsText(name)) {
            report.ranked.push_back(pair);
        }
    }
    for (const TargetSkill &skill : model.targets()) {
        if (skill.kind == SkillTargetKind::Trigram && skill.exposures >= config.minimumRunExposures &&
            allowed.allowsText(skill.target)) {
            const auto pair = pairs.find(tail(skill.target, 2));
            const double baseline =
                pair == pairs.end()
                    ? otherContexts(skill, SkillTargetKind::Key, 1, report.averageErrorRate)
                    : otherContexts(skill, SkillTargetKind::Bigram, 2, pair->second.baselineRate);
            const double latencyMs = pair == pairs.end() ? keyEstimate(skill.target).latencyMs : pairLatencyMs[pair->first];
            TargetAssessment item = estimate(skill, sessions, baseline, latencyMs, config);
            conclude(item, config);
            report.ranked.push_back(std::move(item));
        }
    }

    // Keys the learner has been taught but never typed: nothing is known, so they are worth a look.
    for (const std::string &key : allowed.keys()) {
        if (model.find(SkillTargetKind::Key, key) == nullptr) {
            TargetSkill unseen;
            unseen.target = key;
            unseen.lastSession = sessions;
            TargetAssessment item = estimate(unseen, sessions, report.averageErrorRate, 0.0, config);
            conclude(item, config);
            report.ranked.push_back(std::move(item));
        }
    }

    std::sort(report.ranked.begin(), report.ranked.end(), [](const TargetAssessment &left, const TargetAssessment &right) {
        if (left.priority != right.priority) {
            return left.priority > right.priority;
        }
        if (left.kind != right.kind) {
            return left.kind < right.kind;
        }
        return left.target < right.target;
    });
    return report;
}

std::vector<TargetAssessment> chooseFocus(const SkillReport &report, std::size_t count, std::mt19937 &rng) {
    std::vector<TargetAssessment> pool(report.ranked.begin(),
                                       report.ranked.begin() +
                                           static_cast<std::ptrdiff_t>(std::min(report.ranked.size(), count * 3)));
    std::vector<TargetAssessment> chosen;
    while (chosen.size() < count && !pool.empty()) {
        double total = 0.0;
        for (const TargetAssessment &item : pool) {
            total += item.priority;
        }
        // mt19937's output is fixed by the standard, unlike the library's distributions, so a seed always draws the
        // same focus.
        double ticket = static_cast<double>(rng()) / 4294967296.0 * total;
        auto pick = pool.begin();
        for (; pick + 1 != pool.end(); ++pick) {
            ticket -= pick->priority;
            if (ticket < 0.0) {
                break;
            }
        }
        chosen.push_back(*pick);
        pool.erase(pick);
    }
    return chosen;
}

}  // namespace typing::application
