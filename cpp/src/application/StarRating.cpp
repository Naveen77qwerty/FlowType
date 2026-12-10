#include "application/StarRating.h"

#include <cmath>

namespace typing::application {

int starsFor(double accuracyPercent, double passThreshold, StarThresholds thresholds) noexcept {
    if (!std::isfinite(accuracyPercent) || accuracyPercent <= 0.0 || accuracyPercent < passThreshold) {
        return 0;
    }
    if (accuracyPercent >= thresholds.three) {
        return 3;
    }
    if (accuracyPercent >= thresholds.two) {
        return 2;
    }
    return 1;
}

}  // namespace typing::application
