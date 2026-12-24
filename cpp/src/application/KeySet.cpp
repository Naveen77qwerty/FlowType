#include "application/KeySet.h"

#include "application/Utf8.h"

#include <string_view>
#include <utility>

namespace typing::application {

namespace {

/// The character a lesson key id types, as observations name it.
std::string fromLessonId(std::string key) {
    for (char &character : key) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    if (key == " ") return "space";
    if (key == "enter") return "\n";
    if (key == "tab") return "\t";
    if (key == "comma") return ",";
    if (key == "period") return ".";
    if (key == "semicolon") return ";";
    if (key == "quote") return "'";
    if (key == "slash") return "/";
    return key;
}

/// The unshifted key a shifted symbol is typed with on a US keyboard, or 0 when `symbol` is not one.
char32_t unshifted(char32_t symbol) {
    constexpr std::u32string_view shifted = U"~!@#$%^&*()_+{}|:\"<>?";
    constexpr std::u32string_view base = U"`1234567890-=[]\\;',./";
    const std::size_t at = shifted.find(symbol);
    return at == std::u32string_view::npos ? 0 : base[at];
}

}  // namespace

KeySet KeySet::fromKeys(const std::vector<std::string> &keys) {
    KeySet set;
    set.unrestricted_ = false;
    for (const std::string &key : keys) {
        std::string name = fromLessonId(key);
        if (name == "shift") {
            set.shift_ = true;
        } else if (!name.empty()) {
            set.keys_.insert(std::move(name));
        }
    }
    return set;
}

bool KeySet::allowsKey(std::string_view key) const {
    return unrestricted_ || keys_.count(std::string(key)) > 0;
}

bool KeySet::allowsText(std::string_view text) const {
    if (unrestricted_) {
        return true;
    }
    for (char32_t character : fromUtf8(text)) {
        bool needsShift = false;
        if (character >= U'A' && character <= U'Z') {
            character += U'a' - U'A';
            needsShift = true;
        } else if (const char32_t base = unshifted(character)) {
            character = base;
            needsShift = true;
        }
        if ((needsShift && !shift_) || !allowsKey(character == U' ' ? "space" : toUtf8(character))) {
            return false;
        }
    }
    return true;
}

}  // namespace typing::application
