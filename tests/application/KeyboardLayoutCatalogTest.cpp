#include "application/KeyboardLayout.h"
#include "application/Utf8.h"
#include "domain/UserProfile.h"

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

void testCatalogListsTheDropdownLayoutsThenTheAddedOnes() {
    const auto &all = KeyboardLayout::all();
    assert(all.size() == 36);  // the 30 of the Typing.com dropdown, then 6 popular layouts it lacks
    const std::vector<std::string> expectedIds{
        "us", "uk-pc", "uk", "ca-en", "ca-fr", "es-latam", "es", "fr", "it", "pt",
        "br-abnt2", "br-abnt", "br-pro", "no", "da", "sv", "fi", "de", "de-ch", "fr-ch",
        "ja", "zh", "hr", "et", "is", "tr-f", "tr-q", "he", "dvorak", "colemak",
        "us-intl", "ie", "pl", "cs", "sk", "hu"};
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
            // The one exception is Hebrew: the live capture prints / on the Q key and, as on US, on the slash key.
            const bool knownDuplicate = layout->id() == "he" && key.base == U'/';
            if (!bases.insert(key.base).second && !knownDuplicate) {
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

/// Appendix A of the layouts doc: what the live site printed at the 30 letter-block positions of every layout (Japanese
/// is left out: the site prints kana beside the Latin keys, and the typed glyphs are Latin). Positions in this order:
/// Q W E R T Y U I O P  A S D F G H J K L ;  Z X C V B N M , . /   The glyph is its cap label, so letters are capitals
/// (the Turkish dotless and dotted i are I and İ). The catalog must stay equal to the live capture.
void testCatalogMatchesTheLiveCaptureInAppendixA() {
    struct Captured {
        const char *layout;
        const char32_t *glyphs;
    };
    const Captured captured[] = {
        {"us", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"uk-pc", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"uk", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"ca-en", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"ca-fr", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,.É"},
        {"es-latam", U"QWERTYUIOPASDFGHJKLÑZXCVBNM,.Ç"},
        {"es", U"QWERTYUIOPASDFGHJKLÑZXCVBNM,.-"},
        {"fr", U"AZERTYUIOPQSDFGHJKLMWXCVBN,;:="},
        {"it", U"QWERTYUIOPASDFGHJKLÒZXCVBNM,.-"},
        {"pt", U"QWERTYUIOPASDFGHJKLÇZXCVBNM,.-"},
        {"br-abnt2", U"QWERTYUIOPASDFGHJKLÇZXCVBNM,.;"},
        {"br-abnt", U"QWERTYUIOPASDFGHJKLÇZXCVBNM,.;"},
        {"br-pro", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"no", U"QWERTYUIOPASDFGHJKLØZXCVBNM,.-"},
        {"da", U"QWERTYUIOPASDFGHJKLÆZXCVBNM,.-"},
        {"sv", U"QWERTYUIOPASDFGHJKLÖZXCVBNM,.-"},
        {"fi", U"QWERTYUIOPASDFGHJKLÖZXCVBNM,.-"},
        {"de", U"QWERTZUIOPASDFGHJKLÖYXCVBNM,.-"},
        {"de-ch", U"QWERTZUIOPASDFGHJKLÖYXCVBNM,.-"},
        {"fr-ch", U"QWERTZUIOPASDFGHJKLÉYXCVBNM,.-"},
        {"zh", U"QWERTYUIOPASDFGHJKL;ZXCVBNM,./"},
        {"hr", U"QWERTZUIOPASDFGHJKLČYXCVBNM,.-"},
        {"et", U"QWERTYUIOPASDFGHJKLÖZXCVBNM,.-"},
        {"is", U"QWERTYUIOPASDFGHJKLÆZXCVBNM,.Þ"},
        {"tr-f", U"FGĞIODRNHPUİEAÜTKMLYJÖVCÇZSB.,"},
        {"tr-q", U"QWERTYUIOPASDFGHJKLŞZXCVBNMÖÇ."},
        {"he", U"/'קראטוןםפשדגכעיחלךףזסבהנמצתץ/"},
        {"dvorak", U"',.PYFGCRLAOEUIDHTNS;QJKXBMWVZ"},
        {"colemak", U"QWFPGJLUY;ARSTDHNEIOZXCVBKM,./"},
    };
    const char *positions[] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "a", "s", "d", "f", "g", "h", "j", "k", "l", "semicolon",
                               "z", "x", "c", "v", "b", "n", "m", "comma", "period", "slash"};
    assert(sizeof(captured) / sizeof(captured[0]) == 29);
    for (const Captured &layoutCapture : captured) {
        const KeyboardLayout &layout = KeyboardLayout::byId(layoutCapture.layout);
        assert(layout.id() == layoutCapture.layout);
        for (std::size_t i = 0; i < 30; ++i) {
            const KeyInfo *key = layout.findById(positions[i]);
            std::string expected;
            expected = typing::application::toUtf8(layoutCapture.glyphs[i]);
            if (key == nullptr || key->label != expected) {
                fprintf(stderr, "%s: position %s prints %s, the live capture says %s\n", layoutCapture.layout, positions[i],
                        key ? key->label.c_str() : "(nothing)", expected.c_str());
                assert(false);
            }
        }
    }
}

/// US QWERTY is the default everywhere: first in every list, and what anything unknown falls back to.
void testUsQwertyIsTheDefault() {
    assert(KeyboardLayout::all().front() == &KeyboardLayout::usQwerty() && KeyboardLayout::usQwerty().id() == "us");
    assert(KeyboardLayout::offered().front() == &KeyboardLayout::usQwerty());
    assert(&KeyboardLayout::byId("") == &KeyboardLayout::usQwerty());
    assert(&KeyboardLayout::byId("no-such-layout") == &KeyboardLayout::usQwerty());
    assert(&KeyboardLayout::current() == &KeyboardLayout::usQwerty());  // before anything is chosen
    assert(typing::domain::ProfilePreferences{}.keyboardLayout == "us");
    assert(typing::domain::UserProfile{}.preferences().keyboardLayout == "us");  // a new user starts on US
}

/// The popular layouts added beyond the Typing.com dropdown.
void testAddedLayouts() {
    const KeyboardLayout &us = KeyboardLayout::usQwerty();
    // US International, Irish and Polish (Programmers) print what their parents print at the letter positions.
    for (const char *id : {"us-intl", "pl"}) {
        const KeyboardLayout &layout = KeyboardLayout::byId(id);
        assert(layout.keys().size() == us.keys().size() && layout.hasAltGr());
        for (std::size_t i = 0; i < us.keys().size(); ++i) {
            assert(layout.keys()[i].base == us.keys()[i].base && layout.keys()[i].shifted == us.keys()[i].shifted);
        }
    }
    const KeyboardLayout &irish = KeyboardLayout::byId("ie");
    const KeyboardLayout &british = KeyboardLayout::byId("uk-pc");
    assert(irish.keys().size() == british.keys().size() && irish.hasAltGr());
    for (std::size_t i = 0; i < irish.keys().size(); ++i) {
        assert(irish.keys()[i].base == british.keys()[i].base && irish.keys()[i].shifted == british.keys()[i].shifted);
    }
    // Czech, Slovak and Hungarian are QWERTZ boards, with a letter on the right-pinky slot.
    for (const char *id : {"cs", "sk", "hu"}) {
        const KeyboardLayout &layout = KeyboardLayout::byId(id);
        assert(layout.keyId(U'z') == "y" && layout.keyId(U'y') == "z");
        assert(layout.keyId(U',') == "comma" && layout.keyId(U'.') == "period");  // the punctuation the lessons use is where US has it
        assert(layout.hasAltGr() && layout.lessonsReady());
    }
    assert(KeyboardLayout::byId("cs").keyId(U'ů') == "semicolon");
    assert(KeyboardLayout::byId("sk").keyId(U'ô') == "semicolon");
    assert(KeyboardLayout::byId("hu").keyId(U'é') == "semicolon");
    assert(KeyboardLayout::byId("cs").needsShift(U'1') && !KeyboardLayout::byId("cs").needsShift(U'ě'));  // digits need Shift
    assert(KeyboardLayout::byId("hu").keyId(U'í') == "iso-left");
}

/// Only the layouts whose lessons read correctly are offered: groups A, B and C of the doc.
void testOnlyLayoutsWithReadyLessonsAreOffered() {
    std::vector<std::string> ready;
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        if (layout->lessonsReady()) {
            ready.push_back(layout->id());
        }
    }
    const std::vector<std::string> expected{"us",   "uk-pc",   "uk",      "ca-en", "ca-fr", "es-latam", "es",
                                            "it",   "pt",      "br-abnt2", "br-abnt", "br-pro", "no", "da",
                                            "sv",   "fi",      "de",      "de-ch", "fr-ch", "ja",      "zh",
                                            "hr",   "et",      "is",      "us-intl", "ie", "pl", "cs", "sk", "hu"};
    assert(ready == expected);  // 30 of 36: the dropdown's, in its order, then the added ones
    for (const char *held : {"fr", "tr-f", "tr-q", "he", "dvorak", "colemak"}) {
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
    assert(KeyboardLayout::byId("tr-q").find(U'i')->label == "İ");  // the dotted i has its own capital

    // The shifted glyph is not always the capital: the label is the capital of the letter itself.
    assert(KeyboardLayout::byId("it").keyId(U'ò') == "semicolon" && KeyboardLayout::byId("it").find(U'ò')->label == "Ò");
    assert(KeyboardLayout::byId("it").find(U'à')->label == "À" && KeyboardLayout::byId("it").find(U'ù')->label == "Ù");
    assert(KeyboardLayout::byId("it").find(U'è')->label == "È");  // è with é on its shifted side
    assert(KeyboardLayout::byId("de-ch").find(U'ü')->label == "Ü" && KeyboardLayout::byId("de-ch").find(U'ö')->label == "Ö");
    assert(KeyboardLayout::byId("hr").find(U'č')->label == "Č" && KeyboardLayout::byId("hr").find(U'đ')->label == "Đ");
    assert(KeyboardLayout::byId("he").find(U'ש')->label == "ש");  // no case: the letter itself
    // Every a-z letter key of every layout is labelled with a capital, never a lower-case letter (the Turkish dotted i
    // has its own capital, İ).
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        for (const KeyInfo &key : layout->keys()) {
            if (key.base >= U'a' && key.base <= U'z') {
                const bool capital = key.label.size() == 1 && key.label[0] >= 'A' && key.label[0] <= 'Z';
                assert(capital || (key.base == U'i' && key.label == "İ"));
            }
        }
    }
}

}  // namespace

int main() {
    testCatalogListsTheDropdownLayoutsThenTheAddedOnes();
    testUsQwertyIsTheDefault();
    testAddedLayouts();
    testEveryPositionKeepsItsFingerOnEveryLayout();
    testNoGlyphIsOnTwoKeys();
    testCatalogMatchesTheLiveCaptureInAppendixA();
    testOnlyLayoutsWithReadyLessonsAreOffered();
    testHomeRowsMatchTheDoc();
    testJPromptsMatchTheSite();
    testChapterSlotsMatchTheDoc();
    testSpecificLayoutFacts();
    return 0;
}
