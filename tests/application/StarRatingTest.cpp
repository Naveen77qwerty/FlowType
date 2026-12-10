#include "application/StarRating.h"

#include <cassert>

using typing::application::StarThresholds;
using typing::application::starsFor;

int main() {
    // Learn lessons pass at 80%.
    assert(starsFor(79.9, 80.0) == 0);
    assert(starsFor(80.0, 80.0) == 1);
    assert(starsFor(94.9, 80.0) == 1);
    assert(starsFor(95.0, 80.0) == 2);
    assert(starsFor(97.9, 80.0) == 2);
    assert(starsFor(98.0, 80.0) == 3);
    assert(starsFor(100.0, 80.0) == 3);

    // Reviews pass at 85%.
    assert(starsFor(84.9, 85.0) == 0);
    assert(starsFor(85.0, 85.0) == 1);

    // Lessons with no accuracy gate still need some accuracy to earn a star.
    assert(starsFor(0.0, 0.0) == 0);
    assert(starsFor(60.0, 0.0) == 1);

    // Custom cut-offs, and a pass threshold above the second star.
    assert(starsFor(90.0, 80.0, StarThresholds{90.0, 99.0}) == 2);
    assert(starsFor(96.0, 96.0) == 2);
    return 0;
}
