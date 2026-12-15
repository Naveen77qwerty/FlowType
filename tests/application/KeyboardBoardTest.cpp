#include "application/KeyboardBoard.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <set>
#include <string>
#include <vector>

using typing::application::BoardCap;
using typing::application::boardRows;
using typing::application::KeyboardLayout;
using typing::application::kBoardRows;
using typing::application::kBoardUnits;

namespace {

double rowUnits(const std::vector<BoardCap> &row) {
    double total = 0;
    for (const BoardCap &cap : row) {
        total += cap.units;
    }
    return total;
}

/// The cap at `index` of `row`. A board that is not the shape the check expects says so and stops, instead of reading
/// past the end of the row (which only some standard libraries catch).
const BoardCap &capAt(const std::vector<BoardCap> &row, std::size_t index, const std::string &what) {
    if (index >= row.size()) {
        fprintf(stderr, "%s: wanted cap %zu but the row holds %zu:", what.c_str(), index, row.size());
        for (const BoardCap &cap : row) {
            fprintf(stderr, " %s", cap.id.empty() ? ("[" + cap.label + "]").c_str() : cap.id.c_str());
        }
        fprintf(stderr, "\n");
        assert(false);
    }
    return row[index];
}

/// Whatever the layout, the board keeps its overall shape: five rows, each exactly 15 units wide. This is what
/// makes switching layouts a no-op for the widget's size and for the falling-letter lanes.
void testEveryBoardIsFiveRowsOfFifteenUnits() {
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        const auto rows = boardRows(*layout);
        assert(rows.size() == static_cast<std::size_t>(kBoardRows));
        for (const auto &row : rows) {
            assert(std::abs(rowUnits(row) - kBoardUnits) < 1e-9);
        }
    }
}

/// The board of every layout, as a line each: the check above prints these when a board is not the expected shape, so
/// a machine that builds different boards from the same source says which ones and how.
void reportBoards() {
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        const auto rows = boardRows(*layout);
        fprintf(stderr, "%s: %zu keys, rows", layout->id().c_str(), layout->keys().size());
        for (const auto &row : rows) {
            fprintf(stderr, " %zu", row.size());
        }
        fprintf(stderr, "\n");
    }
}

/// Every key of the layout is drawn exactly once, and nothing else carries a key id.
void testEveryKeyIsDrawnOnce() {
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        std::multiset<std::string> drawn;
        for (const auto &row : boardRows(*layout)) {
            for (const BoardCap &cap : row) {
                if (!cap.id.empty() && cap.id != "shift-left" && cap.id != "shift-right") {
                    drawn.insert(cap.id);
                }
            }
        }
        std::multiset<std::string> keys;
        for (const auto &key : layout->keys()) {
            keys.insert(key.id);
        }
        if (drawn != keys) {
            fprintf(stderr, "%s: drawn keys differ from the layout's keys\n", layout->id().c_str());
            assert(false);
        }
    }
}

void testUsBoardIsTheFamiliarAnsiBoard() {
    const auto rows = boardRows(KeyboardLayout::usQwerty());
    assert(rows[1].front().label == "Tab" && rows[1].back().id == "backslash" && rows[1].back().units == 1.5);
    assert(rows[2].back().label == "Enter" && rows[2].back().units == 2.25 && rows[2].back().shape == BoardCap::Shape::Normal);
    assert(rows[3].front().units == 2.25 && rows[3].back().units == 2.75);
    // No Menu key, and a centred Space: 3 x 1.25 | 7.5 | 3 x 1.25.
    assert(rows[4].size() == 7);
    assert(capAt(rows[4], 3, "us row 4").id == "space" && rows[4][3].units == 7.5);
    assert(capAt(rows[4], 4, "us row 4").label == "Alt");
    for (const auto &row : rows) {
        for (const BoardCap &cap : row) {
            assert(cap.label != "Menu");
        }
    }
}

void testIsoBoardsHaveTheExtraKeysAndAnLShapedEnter() {
    for (const char *id : {"de", "es", "fr", "uk-pc", "tr-f", "is", "no"}) {
        const auto rows = boardRows(KeyboardLayout::byId(id));
        // Top-right: the Enter starts in the QWERTY row, and the home row leaves room under it. No backslash key.
        assert(rows[1].back().id == "enter" && rows[1].back().shape == BoardCap::Shape::IsoEnter && rows[1].back().units == 1.5);
        assert(rows[2].back().shape == BoardCap::Shape::Spacer && rows[2].back().units == 1.25);
        assert(rows[2].size() >= 2 && capAt(rows[2], rows[2].size() - 2, std::string(id) + " row 2").id == "iso-right");
        // Bottom: a short left Shift and the extra key right after it.
        assert(capAt(rows[3], 0, std::string(id) + " row 3").id == "shift-left" && rows[3][0].units == 1.25 &&
               capAt(rows[3], 1, std::string(id) + " row 3").id == "iso-left");
        assert(rows[3].back().units == 2.75);
        for (const BoardCap &cap : rows[1]) {
            assert(cap.id != "backslash");
        }
    }
    // ABNT2 has one more key after slash, so its right Shift is shorter; ABNT does not.
    assert(boardRows(KeyboardLayout::byId("br-abnt2"))[3].back().units == 1.75);
    const auto abnt2Bottom = boardRows(KeyboardLayout::byId("br-abnt2"))[3];
    assert(std::any_of(abnt2Bottom.begin(), abnt2Bottom.end(),
                       [](const BoardCap &cap) { return cap.id == "iso-slash"; }));
    assert(boardRows(KeyboardLayout::byId("br-abnt"))[3].back().units == 2.75);
}

void testAltGrReplacesTheRightAltOnTheLayoutsThatHaveIt() {
    std::size_t withAltGr = 0;
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        const auto rows = boardRows(*layout);  // held: the bottom row below is a reference into it
        const auto &bottom = rows[4];
        assert(capAt(bottom, 2, layout->id() + " row 4").label == "Alt");  // the left Alt is always Alt
        assert(capAt(bottom, 4, layout->id() + " row 4").label == (layout->hasAltGr() ? "AltGr" : "Alt"));
        withAltGr += layout->hasAltGr() ? 1 : 0;
    }
    assert(withAltGr == 24);  // layouts 6 to 20 and 23 to 25 in the doc (Brazilian Pro included), plus 6 added ones
    for (const char *id : {"us", "uk-pc", "uk", "ca-en", "ca-fr", "ja", "zh", "tr-f", "tr-q", "he", "dvorak", "colemak"}) {
        assert(!KeyboardLayout::byId(id).hasAltGr());
    }
    for (const char *id : {"de", "fr", "es", "br-pro", "is", "hr", "us-intl", "ie", "pl", "cs", "sk", "hu"}) {
        assert(KeyboardLayout::byId(id).hasAltGr());
    }
}

}  // namespace

int main() {
    reportBoards();  // only read when something below fails
    testEveryBoardIsFiveRowsOfFifteenUnits();
    testEveryKeyIsDrawnOnce();
    testUsBoardIsTheFamiliarAnsiBoard();
    testIsoBoardsHaveTheExtraKeysAndAnLShapedEnter();
    testAltGrReplacesTheRightAltOnTheLayoutsThatHaveIt();
    return 0;
}
