#include "application/KeyboardLayout.h"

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

}  // namespace

KeyboardLayout::KeyboardLayout(std::string id, std::string name, std::vector<KeyInfo> keys)
    : id_(std::move(id)), name_(std::move(name)), keys_(std::move(keys)) {}

const KeyboardLayout& KeyboardLayout::usQwerty() {
    static const KeyboardLayout layout = [] {
        std::vector<KeyInfo> keys;
        keys.reserve(usSpecs.size());
        for (const auto& spec : usSpecs) {
            keys.push_back({spec.base, spec.shifted, spec.hand, spec.finger, spec.row, spec.id, spec.label});
        }
        return KeyboardLayout("us", "United States Standard", std::move(keys));
    }();
    return layout;
}

const std::vector<const KeyboardLayout*>& KeyboardLayout::all() {
    static const std::vector<const KeyboardLayout*> layouts{&usQwerty()};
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
