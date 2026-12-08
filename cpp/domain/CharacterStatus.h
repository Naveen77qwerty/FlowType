#pragma once

namespace typing::domain {

/// Visual/logical status of a single character position in a prompt.
enum class CharacterStatus {
    Pending,   ///< Not yet reached by the user's input.
    Current,   ///< Next prompt position to be typed.
    Correct,   ///< Typed character matches the prompt character.
    Incorrect  ///< Typed character does not match the prompt character.
};

/// Learning path in which an attempt or result occurred.
enum class SessionMode {
    Practice,
    Teaching
};

}  // namespace typing::domain
