#include "application/KeyboardLayout.h"

#include <cassert>

using typing::application::Finger;
using typing::application::Hand;
using typing::application::KeyboardLayout;

int main() {
    const auto& layout = KeyboardLayout::usQwerty();

    // Home row fingers.
    assert(layout.find(U'f')->finger == Finger::Index);
    assert(layout.find(U'f')->hand == Hand::Left);
    assert(layout.find(U';')->finger == Finger::Pinky);
    assert(layout.keyId(U';') == "semicolon");

    // Shift detection.
    assert(layout.needsShift(U'F'));
    assert(layout.needsShift(U':'));
    assert(layout.needsShift(U'!'));
    assert(layout.needsShift(U'?'));
    assert(layout.needsShift(U'"'));
    assert(!layout.needsShift(U'f'));
    assert(!layout.needsShift(U' '));

    // Number row and symbols resolve to the right key.
    assert(layout.keyId(U'1') == "1");
    assert(layout.keyId(U'!') == "1");
    assert(layout.keyId(U'@') == "2");
    assert(layout.keyId(U'$') == "4");
    assert(layout.keyId(U'%') == "5");
    assert(layout.keyId(U'&') == "7");
    assert(layout.keyId(U'*') == "8");
    assert(layout.keyId(U'(') == "9");
    assert(layout.keyId(U')') == "0");
    assert(layout.find(U'5')->finger == Finger::Index);
    assert(layout.find(U'6')->hand == Hand::Right);

    // Enter and Tab are real keys, never shifted.
    assert(layout.keyId(U'\n') == "enter");
    assert(layout.find(U'\n')->finger == Finger::Pinky);
    assert(layout.keyId(U'\t') == "tab");
    assert(!layout.needsShift(U'\n'));

    // The grave and backslash keys exist, with ~ and | on their shifted side, so every printed key can be a target.
    assert(layout.keyId(U'`') == "grave" && layout.keyId(U'~') == "grave");
    assert(layout.needsShift(U'~') && !layout.needsShift(U'`'));
    assert(layout.find(U'`')->finger == Finger::Pinky && layout.find(U'`')->hand == Hand::Left);
    assert(layout.keyId(U'\\') == "backslash" && layout.keyId(U'|') == "backslash");
    assert(layout.needsShift(U'|') && !layout.needsShift(U'\\'));
    assert(layout.find(U'|')->finger == Finger::Pinky && layout.find(U'|')->hand == Hand::Right);

    // Layouts are looked up by id; an unknown id gives US, and US is the layout in use until another is chosen.
    assert(layout.id() == "us" && !layout.name().empty());
    assert(&KeyboardLayout::byId("us") == &layout);
    assert(&KeyboardLayout::byId("no-such-layout") == &layout);
    assert(!KeyboardLayout::all().empty() && KeyboardLayout::all().front() == &layout);
    assert(&KeyboardLayout::current() == &layout);
    KeyboardLayout::setCurrent(layout);
    assert(&KeyboardLayout::current() == &layout);

    // Space is a thumb key; unknown characters are not found.
    assert(layout.fingerLabel(U' ') == "thumb");
    assert(layout.find(U'é') == nullptr);
    return 0;
}
