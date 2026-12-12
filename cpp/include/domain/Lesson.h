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
    /// Free writing. Completes once the learner has written `minimumWords`; never scored.
    FreeResponse,
    /// Typing against a clock (`timeLimitSeconds`). Completes at the limit or the end of the text; not gated on accuracy.
    TimedTest,
    /// Weak-key practice. `text` is the fallback passage when no personalised drill is available; not gated on accuracy.
    PersonalizedPractice,
};

/// How a typing screen is drawn. Scoring is identical for every presentation.
enum class TypingPresentation {
    Text,
    Tiles,
    FallingLetters,
    FallingWords,
};

struct LessonScreen {
    std::string id;
    LessonScreenKind kind = LessonScreenKind::Instruction;
    std::string instruction;
    std::string text;
    TypingPresentation presentation = TypingPresentation::Text;
    /// Typing screens only: the text is ordinary language (word lists, lines, sentences, paragraphs) rather than a drill
    /// on particular keys. On another keyboard layout the words are kept as words where the learner can type them,
    /// instead of being rewritten key by key.
    bool naturalText = false;
    /// Instruction screens only: key id (for example "f", "space") the learner must find.
    std::string targetKey;
    /// With targetKey: the learner must type the key's Shift character (for example "!" on the "1" key).
    bool targetShifted = false;
    /// Free-response screens only.
    int minimumWords = 0;
    /// Timed-test and personalised-practice screens only. 0 means untimed.
    int timeLimitSeconds = 0;

    /// True when completing the screen is judged on accuracy.
    [[nodiscard]] bool isAccuracyGated() const noexcept { return kind == LessonScreenKind::Typing; }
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
    std::string chapterId;
    std::string chapterTitle;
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
