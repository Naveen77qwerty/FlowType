#pragma once

#include <string>

namespace typing::domain {

enum class PracticeDifficulty {
    Easy,
    Medium,
    Hard
};

struct PracticePrompt {
    std::string id;
    std::string category;
    PracticeDifficulty difficulty = PracticeDifficulty::Medium;
    std::string text;
};

}  // namespace typing::domain
