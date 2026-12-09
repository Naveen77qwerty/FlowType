#pragma once

#include "application/ContentRepository.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace typing::application {

/// Deterministic/non-repeating practice prompt pool implementing ContentRepository.
class PracticeContentPool final : public ContentRepository {
public:
    explicit PracticeContentPool(std::vector<domain::PracticePrompt> prompts);
    PracticeContentPool(std::vector<domain::PracticePrompt> prompts, std::uint64_t seed);

    [[nodiscard]] const std::vector<domain::PracticePrompt>& allPrompts() const override {
        return prompts_;
    }

    [[nodiscard]] std::vector<std::string> categories() const override;

    [[nodiscard]] std::optional<domain::PracticePrompt> nextPrompt(
        const PracticeFilter& filter = {}) override;

private:
    struct PoolState {
        std::vector<std::size_t> remainingIndices;
        std::optional<std::string> lastServedId;
    };

    [[nodiscard]] static std::string makeFilterKey(const PracticeFilter& filter);
    [[nodiscard]] std::vector<std::size_t> matchingIndices(const PracticeFilter& filter) const;

    std::vector<domain::PracticePrompt> prompts_;
    std::mt19937_64 rng_;
    std::unordered_map<std::string, PoolState> pools_;
};

}  // namespace typing::application
