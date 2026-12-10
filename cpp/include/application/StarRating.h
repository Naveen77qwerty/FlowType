#pragma once

namespace typing::application {

/// Accuracy cut-offs for the second and third star. The first star is the lesson's own pass threshold.
struct StarThresholds {
    double two = 95.0;
    double three = 98.0;
};

/// Stars earned for an accuracy percentage: 0 below the pass threshold (or with no accuracy at all),
/// 1 at the threshold, 2 and 3 at the higher cut-offs. Derived on demand, so nothing extra is saved.
[[nodiscard]] int starsFor(double accuracyPercent, double passThreshold,
                           StarThresholds thresholds = {}) noexcept;

}  // namespace typing::application
