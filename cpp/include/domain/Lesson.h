#pragma once

#include <string>
#include <vector>

namespace typing::domain {

enum class LessonKind {
    Instruction,
    FocusedPractice,
    CumulativeReview,
    Assessment,
};

enum class LessonScreenKind {
    Instruction,
    Typing,
    Reflection,
};

struct LessonScreen {
    std::string id;
    LessonScreenKind kind = LessonScreenKind::Instruction;
    std::string instruction;
    std::string text;
};

struct LessonCompletionCriteria {
    double minimumAccuracyPercent = 0.0;
    int minimumTypingScreens = 0;
};

struct Lesson {
    std::string id;
    std::string title;
    int order = 0;
    std::string unitId;
    LessonKind kind = LessonKind::Instruction;
    std::vector<std::string> targetKeys;
    std::vector<std::string> previouslyLearnedKeys;
    std::string instruction;
    std::string fingerGuidance;
    std::vector<LessonScreen> screens;
    LessonCompletionCriteria completion;
    std::vector<std::string> reviewOf;
};

}  // namespace typing::domain
