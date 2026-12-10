#pragma once

#include "application/LessonRepository.h"

#include <string>
#include <string_view>
#include <vector>

namespace typing::infrastructure {

/// Loads, validates, and exposes versioned lesson content from a JSON file.
class JsonLessonContentRepository final : public application::LessonRepository {
public:
    static constexpr int kCurrentSchemaVersion = 1;

    [[nodiscard]] static std::vector<domain::Lesson> loadFromFile(const std::string& filePath);
    [[nodiscard]] static std::vector<domain::Lesson> parseJson(std::string_view jsonUtf8);

    explicit JsonLessonContentRepository(const std::string& filePath);

    [[nodiscard]] const std::vector<domain::Lesson>& lessons() const noexcept override {
        return lessons_;
    }

private:
    std::vector<domain::Lesson> lessons_;
};

}  // namespace typing::infrastructure
