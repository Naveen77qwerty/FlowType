#pragma once

#include "application/KeyboardLayout.h"
#include "application/LessonRepository.h"
#include "domain/Lesson.h"

#include <memory>
#include <string>
#include <vector>

namespace typing::application {

/// How lesson text names a key: its capital for a letter ("Ñ"), a word for common punctuation ("semicolon"), else the
/// glyph itself ("¿"). `shifted` names the key's Shift glyph instead.
[[nodiscard]] std::string keyName(const KeyInfo& key, bool shifted = false);

/// Lessons are written once, by key position, in US glyphs ("J", "semicolon", the text "jjjj"). For another layout the
/// same positions are taught with the glyphs that sit there: every typed character and every key name in the text of
/// the position-based course (Learn the Keys 1) is replaced by the glyph at the same position on `layout`.
/// Ids, finger guidance by position and lesson structure are untouched, so progress carries across layouts.
/// Screens marked naturalText (ordinary words and sentences, not key drills) keep their words where the learner can
/// type them with the keys taught so far, so English does not turn into "zou" on a layout that swaps Y and Z.
/// Other courses, and the US layout, come back as written.
[[nodiscard]] std::vector<domain::Lesson> localizeLessons(const std::vector<domain::Lesson>& lessons,
                                                          const KeyboardLayout& layout);

/// A lesson repository that shows another repository's lessons for one layout, and can switch layout.
/// Lessons handed out before setLayout() are invalidated by it.
class LayoutLessonRepository final : public LessonRepository {
public:
    LayoutLessonRepository(std::shared_ptr<const LessonRepository> base, const KeyboardLayout& layout);

    void setLayout(const KeyboardLayout& layout);
    [[nodiscard]] const std::vector<domain::Lesson>& lessons() const noexcept override { return localized_; }

private:
    std::shared_ptr<const LessonRepository> base_;
    std::vector<domain::Lesson> localized_;
};

}  // namespace typing::application
