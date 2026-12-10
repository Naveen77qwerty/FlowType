#pragma once

#include "domain/Lesson.h"

#include <vector>

namespace typing::application {

/// Provides ordered, validated lessons independently of their storage format.
class LessonRepository {
public:
    virtual ~LessonRepository() = default;

    [[nodiscard]] virtual const std::vector<domain::Lesson>& lessons() const noexcept = 0;
};

}  // namespace typing::application
