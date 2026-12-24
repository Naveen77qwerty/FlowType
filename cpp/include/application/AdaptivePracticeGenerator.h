#pragma once

#include "application/ContentRepository.h"
#include "application/ExerciseGenerator.h"
#include "application/KeyErrorAnalyzer.h"
#include "application/PracticeCoach.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace typing::application {

struct AdaptiveDrill {
    domain::PracticePrompt prompt;
    std::vector<std::string> selectedWeakKeys;
    std::vector<std::string> includedLearnedKeys;
    std::string explanation;
    bool personalized = false;
    /// A written drill's focus targets as they stood when it was written, and why each was chosen with a tip on how
    /// to work on it. Empty for a curated prompt.
    std::vector<TargetAssessment> focus;
    std::vector<FocusInsight> insights;
};

struct AdaptivePracticeConfig {
    KeyErrorAnalyzerConfig analysis;
    std::size_t maximumWeakKeys = 3;
    std::size_t maximumPromptCharacters = 180;
    /// Seeds the generated drills; unset, every run differs.
    std::optional<std::uint32_t> seed;
};

/// Finds a short focused drill for a learner.
///
/// Once their skill model has enough evidence, the drill is written for them: a few focus targets (keys, or runs of
/// letters) drawn by weakness, built into a passage of real words using only keys they know. Before that, it falls
/// back to the curated prompt that covers the most weak keys in their saved results.
class AdaptivePracticeGenerator {
public:
    explicit AdaptivePracticeGenerator(
        std::shared_ptr<ContentRepository> contentRepository,
        AdaptivePracticeConfig config = {});

    /// Returns a regular prompt when history is insufficient, or null when no usable content exists.
    [[nodiscard]] std::optional<AdaptiveDrill> recommend(
        const domain::UserProfile& profile,
        const std::vector<std::string>& alreadyLearnedKeys);

private:
    [[nodiscard]] std::optional<AdaptiveDrill> writeDrill(const domain::UserProfile& profile,
                                                          const std::vector<std::string>& learnedKeys);
    [[nodiscard]] std::string focusSignature(
        const std::vector<std::string>& weakKeys,
        const std::vector<std::string>& learnedKeys) const;

    std::shared_ptr<ContentRepository> contentRepository_;
    AdaptivePracticeConfig config_;
    KeyErrorAnalyzer analyzer_;
    ExerciseGenerator exercises_;
    std::mt19937 rng_;
    std::size_t drillsWritten_ = 0;
    std::unordered_map<std::string, std::vector<std::string>> usedPromptIds_;
    std::unordered_map<std::string, std::string> lastPromptIds_;
};

}  // namespace typing::application
