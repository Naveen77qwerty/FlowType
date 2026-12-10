#pragma once

#include "application/ContentRepository.h"
#include "application/PracticeContentPool.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace typing::infrastructure {

/// Loads and validates practice prompts from a JSON file and serves them via
/// PracticeContentPool.
class JsonPracticeContentRepository final : public application::ContentRepository {
public:
    static std::vector<domain::PracticePrompt> loadFromFile(const std::string& filePath);
    static std::vector<domain::PracticePrompt> parseJson(std::string_view jsonUtf8);

    explicit JsonPracticeContentRepository(const std::string& filePath);
    JsonPracticeContentRepository(const std::string& filePath, std::uint64_t seed);

    [[nodiscard]] const std::vector<domain::PracticePrompt>& allPrompts() const override {
        return pool_.allPrompts();
    }

    [[nodiscard]] std::vector<std::string> categories() const override {
        return pool_.categories();
    }

    [[nodiscard]] std::optional<domain::PracticePrompt> nextPrompt(
        const application::PracticeFilter& filter = {}) override {
        return pool_.nextPrompt(filter);
    }

private:
    application::PracticeContentPool pool_;
};

}  // namespace typing::infrastructure
