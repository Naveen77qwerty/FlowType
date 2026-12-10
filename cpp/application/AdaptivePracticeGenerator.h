#pragma once

#include "application/ContentRepository.h"
#include "application/KeyErrorAnalyzer.h"

#include <cstddef>
#include <memory>
#include <optional>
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
};

struct AdaptivePracticeConfig {
    KeyErrorAnalyzerConfig analysis;
    std::size_t maximumWeakKeys = 3;
    std::size_t maximumPromptCharacters = 180;
};

/// Selects short curated content that exercises locally identified weak keys.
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
    [[nodiscard]] std::string focusSignature(
        const std::vector<std::string>& weakKeys,
        const std::vector<std::string>& learnedKeys) const;

    std::shared_ptr<ContentRepository> contentRepository_;
    AdaptivePracticeConfig config_;
    KeyErrorAnalyzer analyzer_;
    std::unordered_map<std::string, std::vector<std::string>> usedPromptIds_;
    std::unordered_map<std::string, std::string> lastPromptIds_;
};

}  // namespace typing::application
