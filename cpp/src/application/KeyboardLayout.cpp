#include "application/KeyboardLayout.h"

#include <algorithm>
#include <array>

namespace typing::application {
namespace {

struct KeySpec {
    char base;
    char shifted;
    Hand hand;
    Finger finger;
    int row;
    double x;
    double width;
    const char* id;
    const char* label;
};

constexpr std::array specs{
    KeySpec{'`','~',Hand::Left,Finger::Pinky,0,0.0,1,"grave","`"},
    KeySpec{'1','!',Hand::Left,Finger::Pinky,0,0.035,1,"1","1"},
    KeySpec{'2','@',Hand::Left,Finger::Ring,0,0.105,1,"2","2"},
    KeySpec{'3','#',Hand::Left,Finger::Middle,0,0.175,1,"3","3"},
    KeySpec{'4','$',Hand::Left,Finger::Index,0,0.245,1,"4","4"},
    KeySpec{'5','%',Hand::Left,Finger::Index,0,0.315,1,"5","5"},
    KeySpec{'6','^',Hand::Right,Finger::Index,0,0.385,1,"6","6"},
    KeySpec{'7','&',Hand::Right,Finger::Index,0,0.455,1,"7","7"},
    KeySpec{'8','*',Hand::Right,Finger::Middle,0,0.525,1,"8","8"},
    KeySpec{'9','(',Hand::Right,Finger::Ring,0,0.595,1,"9","9"},
    KeySpec{'0',')',Hand::Right,Finger::Pinky,0,0.665,1,"0","0"},
    KeySpec{'-','_',Hand::Right,Finger::Pinky,0,0.735,1,"minus","-"},
    KeySpec{'=','+',Hand::Right,Finger::Pinky,0,0.805,1,"equals","="},
    KeySpec{'q','Q',Hand::Left,Finger::Pinky,1,0.105,1,"q","Q"},
    KeySpec{'w','W',Hand::Left,Finger::Ring,1,0.175,1,"w","W"},
    KeySpec{'e','E',Hand::Left,Finger::Middle,1,0.245,1,"e","E"},
    KeySpec{'r','R',Hand::Left,Finger::Index,1,0.315,1,"r","R"},
    KeySpec{'t','T',Hand::Left,Finger::Index,1,0.385,1,"t","T"},
    KeySpec{'y','Y',Hand::Right,Finger::Index,1,0.455,1,"y","Y"},
    KeySpec{'u','U',Hand::Right,Finger::Index,1,0.525,1,"u","U"},
    KeySpec{'i','I',Hand::Right,Finger::Middle,1,0.595,1,"i","I"},
    KeySpec{'o','O',Hand::Right,Finger::Ring,1,0.665,1,"o","O"},
    KeySpec{'p','P',Hand::Right,Finger::Pinky,1,0.735,1,"p","P"},
    KeySpec{'[','{',Hand::Right,Finger::Pinky,1,0.805,1,"bracket-left","["},
    KeySpec{']','}',Hand::Right,Finger::Pinky,1,0.875,1,"bracket-right","]"},
    KeySpec{'\\','|',Hand::Right,Finger::Pinky,1,0.945,1,"backslash","\\"},
    KeySpec{'a','A',Hand::Left,Finger::Pinky,2,0.14,1,"a","A"},
    KeySpec{'s','S',Hand::Left,Finger::Ring,2,0.21,1,"s","S"},
    KeySpec{'d','D',Hand::Left,Finger::Middle,2,0.28,1,"d","D"},
    KeySpec{'f','F',Hand::Left,Finger::Index,2,0.35,1,"f","F"},
    KeySpec{'g','G',Hand::Left,Finger::Index,2,0.42,1,"g","G"},
    KeySpec{'h','H',Hand::Right,Finger::Index,2,0.49,1,"h","H"},
    KeySpec{'j','J',Hand::Right,Finger::Index,2,0.56,1,"j","J"},
    KeySpec{'k','K',Hand::Right,Finger::Middle,2,0.63,1,"k","K"},
    KeySpec{'l','L',Hand::Right,Finger::Ring,2,0.70,1,"l","L"},
    KeySpec{';',':',Hand::Right,Finger::Pinky,2,0.77,1,"semicolon",";"},
    KeySpec{'\'', '"',Hand::Right,Finger::Pinky,2,0.84,1,"quote","'"},
    KeySpec{'z','Z',Hand::Left,Finger::Pinky,3,0.245,1,"z","Z"},
    KeySpec{'x','X',Hand::Left,Finger::Ring,3,0.315,1,"x","X"},
    KeySpec{'c','C',Hand::Left,Finger::Middle,3,0.385,1,"c","C"},
    KeySpec{'v','V',Hand::Left,Finger::Index,3,0.455,1,"v","V"},
    KeySpec{'b','B',Hand::Left,Finger::Index,3,0.525,1,"b","B"},
    KeySpec{'n','N',Hand::Right,Finger::Index,3,0.595,1,"n","N"},
    KeySpec{'m','M',Hand::Right,Finger::Index,3,0.665,1,"m","M"},
    KeySpec{',','<',Hand::Right,Finger::Middle,3,0.735,1,"comma",","},
    KeySpec{'.','>',Hand::Right,Finger::Ring,3,0.805,1,"period","."},
    KeySpec{'/','?',Hand::Right,Finger::Pinky,3,0.875,1,"slash","/"},
    KeySpec{'\t','\t',Hand::Left,Finger::Pinky,1,0.035,1,"tab","Tab"},
    KeySpec{'\n','\n',Hand::Right,Finger::Pinky,2,0.915,2,"enter","Enter"},
    KeySpec{' ',' ',Hand::Either,Finger::Thumb,4,0.50,6.25,"space","Space"},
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

KeyboardLayout::KeyboardLayout() {
    keys_.reserve(specs.size());
    for (const auto& spec : specs) {
        keys_.push_back({static_cast<char32_t>(spec.base), static_cast<char32_t>(spec.shifted),
                         spec.hand, spec.finger, spec.row, spec.x, spec.width, spec.id, spec.label});
    }
}

const KeyboardLayout& KeyboardLayout::usQwerty() {
    static const KeyboardLayout layout;
    return layout;
}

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
