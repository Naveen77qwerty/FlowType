#pragma once

#include "application/KeyboardLayout.h"

#include <string>
#include <vector>

namespace typing::application {

/// One cap on the drawn board.
struct BoardCap {
    enum class Shape {
        Normal,
        /// The L-shaped Enter of ISO boards: `units` wide in its own row and one row taller, with its lower part
        /// (units - 0.25 wide, flush right) in the row below. The cell it covers there is a Spacer.
        IsoEnter,
        /// Space under part of a taller key; nothing is drawn.
        Spacer,
    };

    std::string label;  ///< For caps that are not a key of the layout (Shift, Ctrl ...); a layout key shows its own label.
    double units = 1.0;
    std::string id;     ///< The layout key's id, "shift-left" / "shift-right", or empty for a cap the course never asks for.
    Shape shape = Shape::Normal;
};

/// Every board is 15 key units wide and 5 rows tall, whatever the layout, so its shape follows from the width alone.
inline constexpr double kBoardUnits = 15.0;
inline constexpr int kBoardRows = 5;

/// The caps of `layout`, row by row. Each row is exactly kBoardUnits wide. ANSI boards have a one-row Enter and a
/// backslash key; ISO boards (those with an "iso-left" key) have the L-shaped Enter, the extra keys, a shorter left
/// Shift, and no backslash. The bottom row has AltGr in place of the right Alt when the layout has it.
[[nodiscard]] std::vector<std::vector<BoardCap>> boardRows(const KeyboardLayout& layout);

}  // namespace typing::application
