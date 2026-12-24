#include "application/AdaptivePracticeGenerator.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <utility>

namespace typing::application {

namespace {

std::string normalizeKey(std::string key) {
    for (char& character : key) {
        const auto value = static_cast<unsigned char>(character);
        character = static_cast<char>(std::tolower(value));
    }
    if (key == "space") {
        return "space";
    }
    return key;
}

/// The text a key types. Lessons name keys by id ("comma", "enter"), while saved results hold the typed character
/// itself (",", "\n"); both must find the same characters in a passage. "shift" types nothing, so it finds nothing.
std::string keyToken(const std::string& key) {
    if (key == "space") return " ";
    if (key == "enter") return "\n";
    if (key == "tab") return "\t";
    if (key == "comma") return ",";
    if (key == "period") return ".";
    if (key == "semicolon") return ";";
    if (key == "quote") return "'";
    if (key == "slash") return "/";
    if (key == "shift") return {};
    return key;
}

/// How a key is named to the learner: never a raw newline or tab character.
std::string displayName(const std::string& key) {
    if (key == "\n") return "enter";
    if (key == "\t") return "tab";
    if (key == " ") return "space";
    return key;
}

bool containsKey(const std::string& text, const std::string& key) {
    const std::string token = keyToken(key);
    if (token.empty()) {
        return false;
    }
    const std::string normalizedText = [&text]() {
        std::string result = text;
        for (char& character : result) {
            const auto value = static_cast<unsigned char>(character);
            character = static_cast<char>(std::tolower(value));
        }
        return result;
    }();
    return normalizedText.find(token) != std::string::npos;
}

std::string promptIdentity(const domain::PracticePrompt& prompt) {
    return prompt.id.empty() ? prompt.text : prompt.id;
}

struct Candidate {
    domain::PracticePrompt prompt;
    std::vector<std::string> weakKeys;
    std::vector<std::string> learnedKeys;
    std::size_t weakCoverage = 0;
    std::size_t rankWeight = 0;
};

}  // namespace

AdaptivePracticeGenerator::AdaptivePracticeGenerator(
    std::shared_ptr<ContentRepository> contentRepository,
    AdaptivePracticeConfig config)
    : contentRepository_(std::move(contentRepository)),
      config_(std::move(config)),
      rng_(config_.seed ? *config_.seed : std::random_device{}()) {}

std::optional<AdaptiveDrill> AdaptivePracticeGenerator::writeDrill(const domain::UserProfile& profile,
                                                                   const std::vector<std::string>& learnedKeys) {
    const domain::SkillModel& skills = profile.skills();
    if (skills.empty()) {
        return std::nullopt;
    }
    // Keys the learner knows: those their finished lessons taught, and any they have typed. With no lessons
    // finished, free practice has already shown them every key.
    KeySet allowed;
    if (!learnedKeys.empty()) {
        std::vector<std::string> keys = learnedKeys;
        for (const domain::TargetSkill& skill : skills.targets()) {
            if (skill.kind == domain::SkillTargetKind::Key) {
                keys.push_back(skill.target);
            }
        }
        allowed = KeySet::fromKeys(keys);
    }
    const SkillReport report = assessSkills(skills, allowed);
    if (!report.sufficientData) {
        return std::nullopt;
    }
    const std::vector<TargetAssessment> focus =
        chooseFocus(report, std::max<std::size_t>(1, config_.maximumWeakKeys), rng_);
    const std::size_t length = config_.maximumPromptCharacters > 80 ? config_.maximumPromptCharacters - 20 : 60;
    PersonalizedExercise exercise = exercises_.generate(focus, allowed, length, rng_);
    if (exercise.text.empty()) {
        return std::nullopt;
    }
    AdaptiveDrill drill;
    drill.prompt.id = "personalized-" + std::to_string(++drillsWritten_);
    drill.prompt.category = "personalized";
    drill.prompt.text = std::move(exercise.text);
    for (const TargetAssessment& target : focus) {
        drill.selectedWeakKeys.push_back(target.target);
    }
    drill.includedLearnedKeys = learnedKeys;
    drill.explanation = explainFocus(focus, report);
    drill.personalized = true;
    drill.focus = focus;
    drill.insights = coachFocus(focus, report, commonSlips(profile));
    return drill;
}

std::optional<AdaptiveDrill> AdaptivePracticeGenerator::recommend(
    const domain::UserProfile& profile,
    const std::vector<std::string>& alreadyLearnedKeys) {
    if (auto written = writeDrill(profile, alreadyLearnedKeys)) {
        return written;
    }
    if (!contentRepository_) {
        return std::nullopt;
    }

    const KeyErrorReport report = analyzer_.analyze(profile, config_.analysis);
    if (!report.sufficientData) {
        const auto fallback = contentRepository_->nextPrompt();
        if (!fallback) {
            return std::nullopt;
        }
        return AdaptiveDrill{
            *fallback,
            {},
            {},
            "There is not enough saved key-error data yet, so this is a regular practice prompt.",
            false,
            {},
            {}};
    }

    const std::size_t weakLimit = std::max<std::size_t>(1, config_.maximumWeakKeys);
    const std::size_t weakCount = std::min(weakLimit, report.rankedWeakKeys.size());
    std::vector<std::string> weakKeys;
    weakKeys.reserve(weakCount);
    for (std::size_t i = 0; i < weakCount; ++i) {
        weakKeys.push_back(normalizeKey(report.rankedWeakKeys[i].expectedKey));
    }

    std::vector<std::string> learnedKeys;
    for (const std::string& key : alreadyLearnedKeys) {
        const std::string normalized = normalizeKey(key);
        if (!normalized.empty() &&
            std::find(learnedKeys.begin(), learnedKeys.end(), normalized) == learnedKeys.end()) {
            learnedKeys.push_back(normalized);
        }
    }

    std::vector<Candidate> candidates;
    for (const domain::PracticePrompt& prompt : contentRepository_->allPrompts()) {
        if (config_.maximumPromptCharacters > 0 &&
            prompt.text.size() > config_.maximumPromptCharacters) {
            continue;
        }
        Candidate candidate;
        candidate.prompt = prompt;
        for (std::size_t rank = 0; rank < weakKeys.size(); ++rank) {
            if (containsKey(prompt.text, weakKeys[rank])) {
                candidate.weakKeys.push_back(weakKeys[rank]);
                ++candidate.weakCoverage;
                candidate.rankWeight += weakKeys.size() - rank;
            }
        }
        if (candidate.weakCoverage == 0) {
            continue;
        }
        for (const std::string& key : learnedKeys) {
            if (containsKey(prompt.text, key)) {
                candidate.learnedKeys.push_back(key);
            }
        }
        candidates.push_back(std::move(candidate));
    }
    if (candidates.empty()) {
        return std::nullopt;
    }

    std::sort(candidates.begin(), candidates.end(), [](const Candidate& left, const Candidate& right) {
        if (left.weakCoverage != right.weakCoverage) {
            return left.weakCoverage > right.weakCoverage;
        }
        if (left.rankWeight != right.rankWeight) {
            return left.rankWeight > right.rankWeight;
        }
        if (left.learnedKeys.size() != right.learnedKeys.size()) {
            return left.learnedKeys.size() > right.learnedKeys.size();
        }
        if (left.prompt.text.size() != right.prompt.text.size()) {
            return left.prompt.text.size() < right.prompt.text.size();
        }
        return left.prompt.id < right.prompt.id;
    });

    const std::string signature = focusSignature(weakKeys, learnedKeys);
    std::vector<std::string>& used = usedPromptIds_[signature];
    auto available = [&used](const Candidate& candidate) {
        const std::string identity = promptIdentity(candidate.prompt);
        return std::find(used.begin(), used.end(), identity) == used.end();
    };
    auto selected = std::find_if(candidates.begin(), candidates.end(), available);
    if (selected == candidates.end()) {
        used.clear();
        selected = candidates.begin();
        const auto last = lastPromptIds_.find(signature);
        if (candidates.size() > 1 && last != lastPromptIds_.end() &&
            promptIdentity(selected->prompt) == last->second) {
            ++selected;
        }
    }

    const std::string identity = promptIdentity(selected->prompt);
    used.push_back(identity);
    lastPromptIds_[signature] = identity;

    std::ostringstream explanation;
    explanation << "Focus on ";
    for (std::size_t i = 0; i < selected->weakKeys.size(); ++i) {
        if (i > 0) {
            explanation << (i + 1 == selected->weakKeys.size() ? " and " : ", ");
        }
        explanation << displayName(selected->weakKeys[i]);
    }
    explanation << ". ";
    for (const std::string& key : selected->weakKeys) {
        const auto ranked = std::find_if(report.rankedWeakKeys.begin(), report.rankedWeakKeys.end(),
                                         [&key](const RankedWeakKey& item) {
                                             return normalizeKey(item.expectedKey) == key;
                                         });
        if (ranked != report.rankedWeakKeys.end()) {
            explanation << ranked->reason << " ";
        }
    }
    if (!selected->learnedKeys.empty()) {
        explanation << "This prompt also includes learned keys: ";
        for (std::size_t i = 0; i < selected->learnedKeys.size(); ++i) {
            if (i > 0) {
                explanation << ", ";
            }
            explanation << displayName(selected->learnedKeys[i]);
        }
        explanation << ".";
    }

    return AdaptiveDrill{
        selected->prompt,
        selected->weakKeys,
        selected->learnedKeys,
        explanation.str(),
        true,
        {},
        {}};
}

std::string AdaptivePracticeGenerator::focusSignature(
    const std::vector<std::string>& weakKeys,
    const std::vector<std::string>& learnedKeys) const {
    std::ostringstream signature;
    for (const std::string& key : weakKeys) {
        signature << key << ',';
    }
    signature << '|';
    for (const std::string& key : learnedKeys) {
        signature << key << ',';
    }
    return signature.str();
}

}  // namespace typing::application
