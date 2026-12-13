#include "application/KeyboardBoard.h"

#include <algorithm>

namespace typing::application {
namespace {

bool isFixedKey(const KeyInfo& key) { return key.id == "tab" || key.id == "enter" || key.id == "space"; }

bool hasKey(const KeyboardLayout& layout, const char* id) {
    return std::any_of(layout.keys().begin(), layout.keys().end(), [id](const KeyInfo& key) { return key.id == id; });
}

/// The layout's own keys of one row, in board order. Tab, Enter and Space are placed by the caller.
void addRowKeys(const KeyboardLayout& layout, int row, std::vector<BoardCap>& caps) {
    for (const KeyInfo& key : layout.keys()) {
        if (key.row == row && !isFixedKey(key)) {
            caps.push_back({{}, key.id == "backslash" ? 1.5 : 1.0, key.id});
        }
    }
}

}  // namespace

std::vector<std::vector<BoardCap>> boardRows(const KeyboardLayout& layout) {
    const bool iso = hasKey(layout, "iso-left");
    std::vector<std::vector<BoardCap>> rows(kBoardRows);

    addRowKeys(layout, 0, rows[0]);
    rows[0].push_back({"Backspace", 2, ""});

    rows[1].push_back({"Tab", 1.5, "tab"});
    addRowKeys(layout, 1, rows[1]);
    if (iso) {
        rows[1].push_back({"Enter", 1.5, "enter", BoardCap::Shape::IsoEnter});
    }

    rows[2].push_back({"Caps", 1.75, ""});
    addRowKeys(layout, 2, rows[2]);
    if (iso) {
        rows[2].push_back({{}, 1.25, {}, BoardCap::Shape::Spacer});
    } else {
        rows[2].push_back({"Enter", 2.25, "enter"});
    }

    // The two Shifts take what the letters leave: 5 units on ANSI, 4 with an extra key left of Z, 3.5 when the
    // bottom row also has an extra key after slash.
    rows[3].push_back({"Shift", iso ? 1.25 : 2.25, "shift-left"});
    addRowKeys(layout, 3, rows[3]);
    rows[3].push_back({"Shift", hasKey(layout, "iso-slash") ? 1.75 : 2.75, "shift-right"});

    // No Menu key: Space takes its width, which makes the row symmetric (3.75 | 7.5 | 3.75).
    rows[4] = {{"Ctrl", 1.25, ""}, {"Win", 1.25, ""},  {"Alt", 1.25, ""},
               {"Space", 7.5, "space"},
               {layout.hasAltGr() ? "AltGr" : "Alt", 1.25, ""}, {"Win", 1.25, ""}, {"Ctrl", 1.25, ""}};
    return rows;
}

}  // namespace typing::application
