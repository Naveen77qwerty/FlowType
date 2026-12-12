#include "application/KeyboardLayout.h"

#include "application/Utf8.h"
#include "KeyboardLayoutCatalog.h"

#include <algorithm>
#include <array>
#include <utility>

namespace typing::application {
namespace {

struct KeySpec {
    char32_t base;
    char32_t shifted;
    Hand hand;
    Finger finger;
    int row;
    const char* id;
    const char* label;
};

constexpr std::array usSpecs{
    KeySpec{'`','~',Hand::Left,Finger::Pinky,0,"grave","`"},
    KeySpec{'1','!',Hand::Left,Finger::Pinky,0,"1","1"},
    KeySpec{'2','@',Hand::Left,Finger::Ring,0,"2","2"},
    KeySpec{'3','#',Hand::Left,Finger::Middle,0,"3","3"},
    KeySpec{'4','$',Hand::Left,Finger::Index,0,"4","4"},
    KeySpec{'5','%',Hand::Left,Finger::Index,0,"5","5"},
    KeySpec{'6','^',Hand::Right,Finger::Index,0,"6","6"},
    KeySpec{'7','&',Hand::Right,Finger::Index,0,"7","7"},
    KeySpec{'8','*',Hand::Right,Finger::Middle,0,"8","8"},
    KeySpec{'9','(',Hand::Right,Finger::Ring,0,"9","9"},
    KeySpec{'0',')',Hand::Right,Finger::Pinky,0,"0","0"},
    KeySpec{'-','_',Hand::Right,Finger::Pinky,0,"minus","-"},
    KeySpec{'=','+',Hand::Right,Finger::Pinky,0,"equals","="},
    KeySpec{'q','Q',Hand::Left,Finger::Pinky,1,"q","Q"},
    KeySpec{'w','W',Hand::Left,Finger::Ring,1,"w","W"},
    KeySpec{'e','E',Hand::Left,Finger::Middle,1,"e","E"},
    KeySpec{'r','R',Hand::Left,Finger::Index,1,"r","R"},
    KeySpec{'t','T',Hand::Left,Finger::Index,1,"t","T"},
    KeySpec{'y','Y',Hand::Right,Finger::Index,1,"y","Y"},
    KeySpec{'u','U',Hand::Right,Finger::Index,1,"u","U"},
    KeySpec{'i','I',Hand::Right,Finger::Middle,1,"i","I"},
    KeySpec{'o','O',Hand::Right,Finger::Ring,1,"o","O"},
    KeySpec{'p','P',Hand::Right,Finger::Pinky,1,"p","P"},
    KeySpec{'[','{',Hand::Right,Finger::Pinky,1,"bracket-left","["},
    KeySpec{']','}',Hand::Right,Finger::Pinky,1,"bracket-right","]"},
    KeySpec{'\\','|',Hand::Right,Finger::Pinky,1,"backslash","\\"},
    KeySpec{'a','A',Hand::Left,Finger::Pinky,2,"a","A"},
    KeySpec{'s','S',Hand::Left,Finger::Ring,2,"s","S"},
    KeySpec{'d','D',Hand::Left,Finger::Middle,2,"d","D"},
    KeySpec{'f','F',Hand::Left,Finger::Index,2,"f","F"},
    KeySpec{'g','G',Hand::Left,Finger::Index,2,"g","G"},
    KeySpec{'h','H',Hand::Right,Finger::Index,2,"h","H"},
    KeySpec{'j','J',Hand::Right,Finger::Index,2,"j","J"},
    KeySpec{'k','K',Hand::Right,Finger::Middle,2,"k","K"},
    KeySpec{'l','L',Hand::Right,Finger::Ring,2,"l","L"},
    KeySpec{';',':',Hand::Right,Finger::Pinky,2,"semicolon",";"},
    KeySpec{'\'', '"',Hand::Right,Finger::Pinky,2,"quote","'"},
    KeySpec{'z','Z',Hand::Left,Finger::Pinky,3,"z","Z"},
    KeySpec{'x','X',Hand::Left,Finger::Ring,3,"x","X"},
    KeySpec{'c','C',Hand::Left,Finger::Middle,3,"c","C"},
    KeySpec{'v','V',Hand::Left,Finger::Index,3,"v","V"},
    KeySpec{'b','B',Hand::Left,Finger::Index,3,"b","B"},
    KeySpec{'n','N',Hand::Right,Finger::Index,3,"n","N"},
    KeySpec{'m','M',Hand::Right,Finger::Index,3,"m","M"},
    KeySpec{',','<',Hand::Right,Finger::Middle,3,"comma",","},
    KeySpec{'.','>',Hand::Right,Finger::Ring,3,"period","."},
    KeySpec{'/','?',Hand::Right,Finger::Pinky,3,"slash","/"},
    KeySpec{'\t','\t',Hand::Left,Finger::Pinky,1,"tab","Tab"},
    KeySpec{'\n','\n',Hand::Right,Finger::Pinky,2,"enter","Enter"},
    KeySpec{' ',' ',Hand::Either,Finger::Thumb,4,"space","Space"},
};

const char* fingerName(Finger finger) {
    switch (finger) {
        case Finger::Pinky: return "pinky";
        case Finger::Ring: return "ring";
        case Finger::Middle: return "middle";
        case Finger::Index: return "index";
        case Finger::Thumb: return "thumb";
    }
    return "index";
}

const char* handName(Hand hand) {
    switch (hand) {
        case Hand::Left: return "left";
        case Hand::Right: return "right";
        case Hand::Either: return "either";
    }
    return "either";
}

/// Latin letters (with or without accents) and the Hebrew, Greek and other scripts above them; not punctuation or symbols.
bool isLetterGlyph(char32_t c) {
    return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= 0xC0 && c != 0xD7 && c != 0xF7);
}

/// The capital of a lowercase letter: ASCII, Latin-1, and Latin Extended-A (the letters of the Central and Eastern
/// European and Turkish layouts). Letters without case (Hebrew) and anything else come back unchanged.
char32_t capitalOf(char32_t c) {
    if (c >= U'a' && c <= U'z') {
        return c - 0x20;
    }
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) {
        return c - 0x20;
    }
    if (c == 0x131) {
        return U'I';  // dotless ı
    }
    // Latin Extended-A pairs each capital with the lowercase letter that follows it, in three runs whose lowercase
    // letters are the odd, the even, and again the odd code points.
    if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) {
        return c % 2 == 1 ? c - 1 : c;
    }
    if (c >= 0x139 && c <= 0x148) {
        return c % 2 == 0 ? c - 1 : c;
    }
    if (c == 0x17A || c == 0x17C || c == 0x17E) {
        return c - 1;
    }
    return c;
}

/// What the cap shows: the capital of a letter key (as on a printed keyboard), else the unshifted glyph. The shifted
/// glyph is not always the capital: on the Italian ò key it is ç, and Turkish has two different I keys.
std::string labelFor(char32_t base, char32_t shifted) {
    if (!isLetterGlyph(base)) {
        return toUtf8(base);
    }
    return toUtf8(base == U'i' && shifted == 0x130 ? shifted : capitalOf(base));  // Turkish dotted i has İ
}

bool isFixedKey(const KeySpec& spec) {
    const std::string_view id = spec.id;
    return id == "tab" || id == "enter" || id == "space";
}

std::vector<KeyInfo> usKeys() {
    std::vector<KeyInfo> keys;
    keys.reserve(usSpecs.size());
    for (const auto& spec : usSpecs) {
        keys.push_back({spec.base, spec.shifted, spec.hand, spec.finger, spec.row, spec.id, spec.label});
    }
    return keys;
}

/// The keys of a layout given as glyph rows: every US position takes the glyph written for it, so a position keeps its
/// finger on every layout. See GlyphRows for how a row of a different length adds or drops keys.
std::vector<KeyInfo> keysFromGlyphs(const GlyphLayout& layout) {
    std::array<std::vector<const KeySpec*>, 4> positions;
    for (const KeySpec& spec : usSpecs) {
        if (!isFixedKey(spec)) {
            positions[static_cast<std::size_t>(spec.row)].push_back(&spec);
        }
    }

    std::vector<KeyInfo> keys;
    for (std::size_t row = 0; row < positions.size(); ++row) {
        const std::u32string_view base = layout.base.rows[row];
        const std::u32string_view shifted = layout.shifted.rows[row];
        const std::size_t leading = (row == 3 && base.size() >= 11) ? 1 : 0;
        const std::size_t trailing = ((row == 2 || row == 3) && base.size() == 12) ? 1 : 0;
        const auto glyph = [&](std::size_t index) {
            const char32_t b = base[index];
            const char32_t s = index < shifted.size() && shifted[index] != 0 ? shifted[index] : b;
            return std::pair{b, s};
        };
        const auto extra = [&](std::size_t index, const char* id, Hand hand, Finger finger, int rowNumber) {
            const auto [b, s] = glyph(index);
            keys.push_back({b, s, hand, finger, rowNumber, id, labelFor(b, s)});
        };
        if (leading) {
            extra(0, "iso-left", Hand::Left, Finger::Pinky, 3);
        }
        const std::size_t mapped = base.size() - leading - trailing;
        for (std::size_t i = 0; i < mapped && i < positions[row].size(); ++i) {
            const KeySpec& spec = *positions[row][i];
            const auto [b, s] = glyph(leading + i);
            keys.push_back({b, s, spec.hand, spec.finger, spec.row, spec.id, labelFor(b, s)});
        }
        if (trailing) {
            extra(base.size() - 1, row == 2 ? "iso-right" : "iso-slash", Hand::Right, Finger::Pinky,
                  static_cast<int>(row));
        }
    }
    for (const KeySpec& spec : usSpecs) {
        if (isFixedKey(spec)) {
            keys.push_back({spec.base, spec.shifted, spec.hand, spec.finger, spec.row, spec.id, spec.label});
        }
    }
    return keys;
}

}  // namespace

KeyboardLayout::KeyboardLayout(std::string id, std::string name, std::vector<KeyInfo> keys, bool altGr,
                               bool lessonsReady)
    : id_(std::move(id)), name_(std::move(name)), altGr_(altGr), lessonsReady_(lessonsReady), keys_(std::move(keys)) {}

const KeyboardLayout& KeyboardLayout::usQwerty() { return *all().front(); }

const std::vector<const KeyboardLayout*>& KeyboardLayout::all() {
    static const std::vector<KeyboardLayout> storage = [] {
        std::vector<KeyboardLayout> layouts;
        layouts.reserve(1 + glyphLayouts().size());
        layouts.push_back(KeyboardLayout("us", "United States Standard", usKeys()));
        for (const GlyphLayout& layout : glyphLayouts()) {
            layouts.push_back(KeyboardLayout(layout.id, layout.name, keysFromGlyphs(layout), layout.altGr,
                                         layoutLessonsReady(layout.id)));
        }
        return layouts;
    }();
    static const std::vector<const KeyboardLayout*> pointers = [] {
        std::vector<const KeyboardLayout*> result;
        for (const KeyboardLayout& layout : storage) {
            result.push_back(&layout);
        }
        return result;
    }();
    return pointers;
}

const std::vector<const KeyboardLayout*>& KeyboardLayout::offered() {
    static const std::vector<const KeyboardLayout*> layouts = [] {
        std::vector<const KeyboardLayout*> result;
        for (const KeyboardLayout* layout : all()) {
            if (layout->lessonsReady()) {
                result.push_back(layout);
            }
        }
        return result;
    }();
    return layouts;
}

const KeyboardLayout& KeyboardLayout::byId(std::string_view id) {
    for (const KeyboardLayout* layout : all()) {
        if (layout->id() == id) {
            return *layout;
        }
    }
    return usQwerty();
}

namespace {
const KeyboardLayout*& currentLayout() {
    static const KeyboardLayout* layout = &KeyboardLayout::usQwerty();
    return layout;
}
}  // namespace

const KeyboardLayout& KeyboardLayout::current() { return *currentLayout(); }

void KeyboardLayout::setCurrent(const KeyboardLayout& layout) { currentLayout() = &layout; }

const KeyInfo* KeyboardLayout::find(char32_t typed) const noexcept {
    const auto found = std::find_if(keys_.begin(), keys_.end(), [typed](const KeyInfo& key) {
        return key.base == typed || key.shifted == typed;
    });
    return found == keys_.end() ? nullptr : &*found;
}

const KeyInfo* KeyboardLayout::findById(std::string_view id) const noexcept {
    const auto found = std::find_if(keys_.begin(), keys_.end(), [id](const KeyInfo& key) { return key.id == id; });
    return found == keys_.end() ? nullptr : &*found;
}

bool KeyboardLayout::needsShift(char32_t typed) const noexcept {
    const KeyInfo* key = find(typed);
    return key && key->shifted != key->base && typed == key->shifted;
}

std::string KeyboardLayout::keyId(char32_t typed) const {
    const KeyInfo* key = find(typed);
    return key ? key->id : std::string{};
}

std::string KeyboardLayout::fingerLabel(char32_t typed) const {
    const KeyInfo* key = find(typed);
    if (!key) return {};
    if (key->hand == Hand::Either) return "thumb";
    return std::string(handName(key->hand)) + " " + fingerName(key->finger) + " finger";
}

}  // namespace typing::application
