#pragma once

#include "domain/PracticePrompt.h"

#include <optional>
#include <string>
#include <vector>

namespace typing::application {

struct PracticeFilter {
    std::optional<std::string> category;
    std::optional<domain::PracticeDifficulty> difficulty;
};

/// Application port for retrieving categorized practice prompts without
/// repeating items until the eligible pool is exhausted.
class ContentRepository {
public:
    virtual ~ContentRepository() = default;

    [[nodiscard]] virtual const std::vector<domain::PracticePrompt>& allPrompts() const = 0;
    [[nodiscard]] virtual std::vector<std::string> categories() const = 0;
    [[nodiscard]] virtual std::optional<domain::PracticePrompt> nextPrompt(
        const PracticeFilter& filter = {}) = 0;
};

}  // namespace typing::application
