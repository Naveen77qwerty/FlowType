#pragma once

#include "domain/CharacterStatus.h"
#include "domain/KeyErrorSummary.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace typing::domain {

/// Immutable-friendly summary record of a completed typing attempt.
///
/// Invariants enforced via normalize():
/// - wpm >= 0.0
/// - accuracy in [0.0, 100.0]
/// - durationSeconds >= 0.0
/// - correctCharacters + incorrectCharacters <= typedLength <= promptLength
struct TestResult {
    std::string id;
    SessionMode mode = SessionMode::Practice;
    std::string contextId;  ///< Prompt ID or lesson ID.

    double wpm = 0.0;
    double accuracy = 0.0;
    double durationSeconds = 0.0;

    std::size_t promptLength = 0;
    std::size_t typedLength = 0;
    std::size_t correctCharacters = 0;
    std::size_t incorrectCharacters = 0;
    std::size_t errorEvents = 0;
    std::vector<KeyErrorSummary> keyErrors;

    std::chrono::system_clock::time_point completedAt = std::chrono::system_clock::now();

    /// Clamps numeric fields to valid domain bounds.
    void normalize() noexcept {
        wpm = std::max(0.0, wpm);
        accuracy = std::clamp(accuracy, 0.0, 100.0);
        durationSeconds = std::max(0.0, durationSeconds);
        typedLength = std::min(typedLength, promptLength);
        correctCharacters = std::min(correctCharacters, typedLength);
        incorrectCharacters = std::min(incorrectCharacters, typedLength - correctCharacters);
        for (KeyErrorSummary& key : keyErrors) {
            key.misses = std::min(key.misses, key.exposures);
            key.correctedMistakes = std::min(key.correctedMistakes, key.substitutions);
            for (TypedKeyErrorSummary& typed : key.typedKeySubstitutions) {
                typed.correctedMistakes = std::min(typed.correctedMistakes, typed.substitutions);
            }
            key.typedKeySubstitutions.erase(
                std::remove_if(key.typedKeySubstitutions.begin(), key.typedKeySubstitutions.end(),
                               [](const TypedKeyErrorSummary& typed) { return typed.typedKey.empty(); }),
                key.typedKeySubstitutions.end());
        }
        keyErrors.erase(
            std::remove_if(keyErrors.begin(), keyErrors.end(),
                           [](const KeyErrorSummary& key) { return key.expectedKey.empty(); }),
            keyErrors.end());
    }
};

}  // namespace typing::domain
