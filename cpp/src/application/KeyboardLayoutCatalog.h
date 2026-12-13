#pragma once

#include <array>
#include <string_view>

namespace typing::application {

/// The glyphs of one layout's four letter-block rows (number, top, home, bottom), one string per row.
/// Glyphs sit in US key order: row 0 is ` 1..0 - = ; row 1 is q..p [ ] \ ; row 2 is a..l ; ' ; row 3 is z..m , . / .
/// A row may differ in length from the US row, which is how ISO boards and other extra or missing keys are written:
///   row 1, 12 glyphs: no backslash key (ISO boards move it to the home row).
///   row 2, 12 glyphs: an extra key after the quote key ("iso-right").
///   row 3, 11 glyphs: an extra key before Z ("iso-left"); 12 glyphs: also an extra key after slash ("iso-slash").
/// Tab, Enter and Space are the same on every layout and are not listed.
struct GlyphRows {
    std::array<std::u32string_view, 4> rows;
};

struct GlyphLayout {
    const char *id;
    const char *name;
    GlyphRows base;
    GlyphRows shifted;
    /// The board has an AltGr key (drawn on 18 layouts: 6 to 20 and 23 to 25 in the doc's numbering).
    bool altGr = false;
};

/// Whether the lessons make sense on this layout, which decides if the app offers it (see KeyboardLayout::lessonsReady).
[[nodiscard]] bool layoutLessonsReady(std::string_view id);

/// Every layout except US: first the 29 of Typing.com's keyboard dropdown, in its order (see docs/Keyboard Layouts and
/// Lesson Changes.md), then the popular layouts the dropdown lacks.
[[nodiscard]] const std::array<GlyphLayout, 35> &glyphLayouts();

}  // namespace typing::application
