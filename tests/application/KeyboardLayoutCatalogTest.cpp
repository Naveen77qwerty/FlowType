#include "application/KeyboardLayout.h"

#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using typing::application::Finger;
using typing::application::Hand;
using typing::application::KeyboardLayout;
using typing::application::KeyInfo;

namespace {

const KeyInfo *byId(const KeyboardLayout &layout, std::string_view id) {
    for (const KeyInfo &key : layout.keys()) {
        if (key.id == id) {
            return &key;
        }
    }
    return nullptr;
}

/// The glyph a position types unshifted, 0 when the layout has no such key.
char32_t glyphAt(const KeyboardLayout &layout, std::string_view id) {
    const KeyInfo *key = byId(layout, id);
    return key ? key->base : 0;
}

void testCatalogLists30LayoutsInDropdownOrder() {
    const auto &all = KeyboardLayout::all();
    assert(all.size() == 30);
    const std::vector<std::string> expectedIds{
        "us", "uk-pc", "uk", "ca-en", "ca-fr", "es-latam", "es", "fr", "it", "pt",
        "br-abnt2", "br-abnt", "br-pro", "no", "da", "sv", "fi", "de", "de-ch", "fr-ch",
        "ja", "zh", "hr", "et", "is", "tr-f", "tr-q", "he", "dvorak", "colemak"};
    std::set<std::string> seen;
    for (std::size_t i = 0; i < all.size(); ++i) {
        assert(all[i]->id() == expectedIds[i]);
        assert(!all[i]->name().empty());
        assert(seen.insert(all[i]->id()).second);
        assert(&KeyboardLayout::byId(all[i]->id()) == all[i]);
    }
}

/// The rule behind the whole lesson plan: a position keeps its hand and finger whatever glyph it prints.
void testEveryPositionKeepsItsFingerOnEveryLayout() {
    const KeyboardLayout &us = KeyboardLayout::usQwerty();
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        std::set<std::string> ids;
        for (const KeyInfo &key : layout->keys()) {
            assert(ids.insert(key.id).second);  // no position twice
            if (const KeyInfo *reference = byId(us, key.id)) {
                assert(key.hand == reference->hand);
                assert(key.finger == reference->finger);
                assert(key.row == reference->row);
            } else if (key.id == "iso-left") {  // left pinky covers the extra key left of Z
                assert(key.hand == Hand::Left && key.finger == Finger::Pinky && key.row == 3);
            } else if (key.id == "iso-right" || key.id == "iso-slash") {  // right pinky covers the other extra keys
                assert(key.hand == Hand::Right && key.finger == Finger::Pinky);
            } else {
                assert(false && "unknown position id");
            }
        }
        // The keys every layout has: Tab, Enter, Space, and the number row.
        assert(byId(*layout, "tab") && byId(*layout, "enter") && byId(*layout, "space"));
        assert(layout->keyId(U' ') == "space" && layout->keyId(U'\n') == "enter" && layout->keyId(U'\t') == "tab");
        // Number row: the 13 keys of every board.
        for (const char *id : {"grave", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "minus", "equals"}) {
            assert(byId(*layout, id) != nullptr);
        }
    }
}

/// Two positions printing the same glyph would make "which key types this?" ambiguous.
void testNoGlyphIsOnTwoKeys() {
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        std::set<char32_t> bases;
        for (const KeyInfo &key : layout->keys()) {
            if (key.id == "tab" || key.id == "enter" || key.id == "space") {
                continue;
            }
            assert(key.base != 0);
            if (!bases.insert(key.base).second) {
                fprintf(stderr, "%s: base glyph U+%04X is on two keys (second: %s)\n", layout->id().c_str(),
                        static_cast<unsigned>(key.base), key.id.c_str());
                assert(false);
            }
        }
        for (const KeyInfo &key : layout->keys()) {
            if (key.shifted != key.base && key.id != "tab" && key.id != "enter" && key.id != "space") {
                if (bases.count(key.shifted)) {
                    fprintf(stderr, "%s: shifted glyph U+%04X of %s is also unshifted on another key\n",
                            layout->id().c_str(), static_cast<unsigned>(key.shifted), key.id.c_str());
                    assert(false);
                }
            }
        }
    }
}

struct HomeRow {
    const char *layout;
    const char32_t *glyphs;  // A S D F G H J K L ; positions
};

/// Section 9.1 of the layouts doc: the home row by layout (the eight home keys plus G and H and the right-pinky slot).
void testHomeRowsMatchTheDoc() {
    const HomeRow rows[] = {
        {"us", U"asdfghjkl;"},    {"uk-pc", U"asdfghjkl;"}, {"br-pro", U"asdfghjkl;"},
        {"fr", U"qsdfghjklm"},    {"dvorak", U"aoeuidhtns"}, {"colemak", U"arstdhneio"},
        {"tr-f", U"uieaütkmly"},  {"tr-q", U"asdfghjklş"},   {"he", U"שדגכעיחלךף"},
        {"de", U"asdfghjklö"},    {"es", U"asdfghjklñ"},     {"it", U"asdfghjklò"},
        {"no", U"asdfghjklø"},    {"da", U"asdfghjklæ"},     {"sv", U"asdfghjklö"},
    };
    const char *positions[] = {"a", "s", "d", "f", "g", "h", "j", "k", "l", "semicolon"};
    for (const HomeRow &row : rows) {
        const KeyboardLayout &layout = KeyboardLayout::byId(row.layout);
        assert(layout.id() == row.layout);
        for (std::size_t i = 0; i < 10; ++i) {
            assert(glyphAt(layout, positions[i]) == row.glyphs[i]);
        }
    }
}

/// Section 5 of the doc: what the live site's J prompt says under Dvorak, Colemak and Türkçe F.
void testJPromptsMatchTheSite() {
    const KeyInfo *dvorak = KeyboardLayout::byId("dvorak").find(U'j');
    assert(dvorak && dvorak->id == "c" && dvorak->hand == Hand::Left && dvorak->finger == Finger::Middle);  // left middle, down
    const KeyInfo *colemak = KeyboardLayout::byId("colemak").find(U'j');
    assert(colemak && colemak->id == "y" && colemak->hand == Hand::Right && colemak->finger == Finger::Index);  // right index, up
    const KeyInfo *turkishF = KeyboardLayout::byId("tr-f").find(U'j');
    assert(turkishF && turkishF->id == "z" && turkishF->hand == Hand::Left && turkishF->finger == Finger::Pinky);  // left pinky, down
    assert(KeyboardLayout::byId("de").find(U'j')->id == "j");  // every other layout keeps J on the J position
}

/// Section 9.2: the glyph at each chapter position, for the layouts whose lists the doc gives in full.
void testChapterSlotsMatchTheDoc() {
    const char *positions[] = {"f", "j", "u", "r", "k", "d", "e", "i", "c", "g", "n", "t", "s", "l", "o",
                               "b", "a", "v", "h", "m", "period", "comma", "w", "x", "semicolon", "q", "y", "p", "z"};
    struct Expected {
        const char *layout;
        const char32_t *glyphs;
    };
    const Expected layouts[] = {
        {"dvorak", U"uhgpte.cjibyonrxakdmvw,qs'fl;"},
        {"colemak", U"tnlpesfucdkgriybavhm.,wxoqj;z"},
        {"tr-f", U"akrımeğnvüzoilhçucts.bgöyfdpj"},
        {"fr", U"fjurkdeicgntslobqvh,:;zxmaypw"},
        {"he", U"כחורלגקןבעמאדךםנשהיצץת'סף/טפז"},
    };
    for (const Expected &expected : layouts) {
        const KeyboardLayout &layout = KeyboardLayout::byId(expected.layout);
        for (std::size_t i = 0; i < 29; ++i) {
            if (glyphAt(layout, positions[i]) != expected.glyphs[i]) {
                fprintf(stderr, "%s: position %s types U+%04X, doc says U+%04X\n", expected.layout, positions[i],
                        static_cast<unsigned>(glyphAt(layout, positions[i])), static_cast<unsigned>(expected.glyphs[i]));
                assert(false);
            }
        }
    }
}

/// Only the layouts whose lessons read correctly are offered: groups A and B of the doc.
void testOnlyLayoutsWithReadyLessonsAreOffered() {
    std::vector<std::string> ready;
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        if (layout->lessonsReady()) {
            ready.push_back(layout->id());
        }
    }
    const std::vector<std::string> expected{"us",       "uk-pc", "uk",  "ca-en", "ca-fr", "es-latam", "es",
                                            "it",       "pt",    "br-abnt2", "br-abnt", "br-pro", "no", "da",
                                            "sv",       "fi",    "ja",  "zh",    "et",    "is"};
    assert(ready == expected);  // 20 of 30, in dropdown order
    for (const char *held : {"fr", "de", "de-ch", "fr-ch", "hr", "tr-f", "tr-q", "he", "dvorak", "colemak"}) {
        assert(!KeyboardLayout::byId(held).lessonsReady());
    }
}

void testSpecificLayoutFacts() {
    // QWERTZ swaps Y and Z.
    for (const char *id : {"de", "de-ch", "fr-ch", "hr"}) {
        const KeyboardLayout &layout = KeyboardLayout::byId(id);
        assert(layout.keyId(U'z') == "y" && layout.keyId(U'y') == "z");
    }
    assert(KeyboardLayout::usQwerty().keyId(U'z') == "z");

    // AZERTY: comma is unshifted at the M position; the period is Shift + the comma position; digits need Shift.
    const KeyboardLayout &fr = KeyboardLayout::byId("fr");
    assert(fr.keyId(U',') == "m" && !fr.needsShift(U','));
    assert(fr.keyId(U'.') == "comma" && fr.needsShift(U'.'));
    assert(fr.keyId(U'1') == "1" && fr.needsShift(U'1') && !fr.needsShift(U'&'));

    // Letters on the right-pinky slot, and the extra keys of ISO boards.
    assert(KeyboardLayout::byId("es").keyId(U'ñ') == "semicolon");
    assert(KeyboardLayout::byId("no").keyId(U'ø') == "semicolon" && KeyboardLayout::byId("da").keyId(U'æ') == "semicolon");
    assert(KeyboardLayout::byId("de").keyId(U'<') == "iso-left" && KeyboardLayout::byId("de").keyId(U'#') == "iso-right");
    assert(KeyboardLayout::byId("br-abnt2").keyId(U'/') == "iso-slash" && KeyboardLayout::byId("br-abnt2").keyId(U';') == "slash");
    assert(KeyboardLayout::byId("br-abnt").find(U'/') == nullptr);  // ABNT types / with AltGr, which is not drawn
    assert(KeyboardLayout::usQwerty().find(U'<')->id == "comma");   // US has no extra key

    // Türkçe Q: dotless ı on the I position, the dotted i right of Ş.
    const KeyboardLayout &trQ = KeyboardLayout::byId("tr-q");
    assert(trQ.keyId(U'ı') == "i" && trQ.keyId(U'i') == "quote" && trQ.needsShift(U'İ') && trQ.needsShift(U'I'));

    // Swiss Deutsch: the shifted ü ö ä keys give è é à.
    const KeyboardLayout &ch = KeyboardLayout::byId("de-ch");
    assert(ch.keyId(U'ü') == ch.keyId(U'è') && ch.needsShift(U'è') && !ch.needsShift(U'ü'));

    // Labels are capitals for letters and the plain glyph for symbols, like the US caps.
    assert(KeyboardLayout::byId("es").find(U'ñ')->label == "Ñ");
    assert(KeyboardLayout::byId("de").find(U'ß')->label == "ß");
    assert(KeyboardLayout::byId("dvorak").find(U'p')->label == "P");
    assert(KeyboardLayout::byId("dvorak").find(U'\'')->label == "'");
    assert(KeyboardLayout::byId("tr-q").find(U'ı')->label == "I");
}

}  // namespace

int main() {
    testCatalogLists30LayoutsInDropdownOrder();
    testEveryPositionKeepsItsFingerOnEveryLayout();
    testNoGlyphIsOnTwoKeys();
    testOnlyLayoutsWithReadyLessonsAreOffered();
    testHomeRowsMatchTheDoc();
    testJPromptsMatchTheSite();
    testChapterSlotsMatchTheDoc();
    testSpecificLayoutFacts();
    return 0;
}
