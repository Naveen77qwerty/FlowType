#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace typing::domain {

struct TypedKeyErrorSummary {
    std::string typedKey;
    std::size_t substitutions = 0;
    std::size_t correctedMistakes = 0;
};

/// Aggregate error counts for one expected key in a single typing attempt.
/// Raw prompt text and typed input are intentionally not retained here.
struct KeyErrorSummary {
    std::string expectedKey;
    std::size_t exposures = 0;
    std::size_t substitutions = 0;
    std::size_t misses = 0;
    std::size_t correctedMistakes = 0;
    std::vector<TypedKeyErrorSummary> typedKeySubstitutions;
};

}  // namespace typing::domain
