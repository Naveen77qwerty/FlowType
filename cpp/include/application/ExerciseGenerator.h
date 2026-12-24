#pragma once

#include "application/KeySet.h"
#include "application/SkillAssessor.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace typing::application {

/// About a thousand common English words, most common first, all lower case.
[[nodiscard]] const std::vector<std::string> &commonWords();

struct PersonalizedExercise {
    std::string text;
    std::vector<TargetAssessment> focus;
};

/// Builds a practice passage around a few focus targets, using only the keys a learner has been taught.
///
/// Most words are drawn for a focus target, common words before rare ones; the rest are ordinary review words. When
/// no real word fits (very early lessons) short key patterns stand in. Punctuation in focus is attached to words, and
/// once shift and the full stop are taught the passage reads as sentences.
class ExerciseGenerator {
public:
    explicit ExerciseGenerator(std::vector<std::string> words = commonWords());

    [[nodiscard]] PersonalizedExercise generate(const std::vector<TargetAssessment> &focus, const KeySet &allowed,
                                                std::size_t characters, std::mt19937 &rng) const;

    [[nodiscard]] const std::vector<std::string> &words() const noexcept { return words_; }

private:
    std::vector<std::string> words_;
};

/// One plain sentence per focus target saying why it was chosen.
[[nodiscard]] std::string explainFocus(const std::vector<TargetAssessment> &focus, const SkillReport &report);

/// The same in one short sentence, for a narrow column: what the passage works on and its strongest finding.
[[nodiscard]] std::string explainFocusBriefly(const std::vector<TargetAssessment> &focus, const SkillReport &report);

}  // namespace typing::application
