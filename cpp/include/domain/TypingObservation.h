#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace typing::domain {

/// What one attempt showed about one practice target.
struct TargetObservation {
    std::string target;
    std::size_t exposures = 0;
    std::size_t errors = 0;
    std::size_t corrected = 0;
    double totalLatencyMs = 0.0;
    std::size_t timed = 0;
};

struct AttemptObservations {
    std::vector<TargetObservation> keys;
    std::vector<TargetObservation> bigrams;
    std::vector<TargetObservation> trigrams;
    double medianLatencyMs = 0.0;
};

}  // namespace typing::domain
