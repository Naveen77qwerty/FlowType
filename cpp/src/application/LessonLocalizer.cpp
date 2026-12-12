#include "application/LessonLocalizer.h"

#include "application/Utf8.h"

#include <array>
#include <cctype>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace typing::application {
namespace {

/// The course whose lessons teach key positions. Later courses mix in punctuation and symbols, whose text and wording
/// depend on the layout in ways the position rule does not cover, and stay as written.
constexpr std::string_view kPositionalUnit = "learn-the-keys-1";

const char* punctuationWord(char32_t glyph) {
    switch (glyph) {
        case U',': return "comma";
        case U'.': return "period";
        case U';': return "semicolon";
        case U':': return "colon";
        case U'\'': return "apostrophe";
        case U'"': return "quote";
        case U'/': return "slash";
        case U'-': return "hyphen";
        default: return nullptr;
    }
}

/// Where each glyph of the US layout sits on `target`: the glyph at the same position, unshifted or shifted.
/// ISO boards have no backslash key; that key lives at the end of their home row.
std::unordered_map<char32_t, char32_t> glyphTable(const KeyboardLayout& target) {
    std::unordered_map<char32_t, char32_t> table;
    for (const KeyInfo& from : KeyboardLayout::usQwerty().keys()) {
        const KeyInfo* to = target.findById(from.id);
        if (!to && from.id == "backslash") {
            to = target.findById("iso-right");
        }
        if (!to) {
            continue;
        }
        table.emplace(from.base, to->base);
        if (from.shifted != from.base) {
            table.emplace(from.shifted, to->shifted);
        }
    }
    return table;
}

std::string translateText(const std::string& text, const std::unordered_map<char32_t, char32_t>& table) {
    std::string out;
    for (const char32_t c : fromUtf8(text)) {
        const auto found = table.find(c);
        out += toUtf8(found == table.end() ? c : found->second);
    }
    return out;
}

bool isAsciiLetter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 && static_cast<unsigned char>(c) < 0x80; }

/// "A" opening a sentence ("A last pass.", "A stream of letters") is the English article, not the A key. A is the key
/// everywhere else, and also at a sentence start when it is followed by one of the few words a key list continues with.
bool isArticle(const std::string& prose, std::size_t start, std::size_t end) {
    std::size_t back = start;
    while (back > 0 && prose[back - 1] == ' ') {
        --back;
    }
    const bool sentenceStart = back == 0 || std::string_view(".!?:\n").find(prose[back - 1]) != std::string_view::npos;
    if (!sentenceStart || end + 1 >= prose.size() || prose[end] != ' ' || !std::islower(static_cast<unsigned char>(prose[end + 1]))) {
        return false;
    }
    std::size_t wordEnd = end + 1;
    while (wordEnd < prose.size() && isAsciiLetter(prose[wordEnd])) {
        ++wordEnd;
    }
    const std::string_view next(prose.data() + end + 1, wordEnd - end - 1);
    return next != "and" && next != "or" && next != "to" && next != "key" && next != "keys" && next != "then";
}

/// One word of lesson prose: a capital letter standing alone names the key at that position, and the words for the
/// keys this course names (semicolon, comma, period) name whatever sits at that position.
std::string translateWord(const std::string& prose, std::size_t start, std::size_t end, const KeyboardLayout& layout) {
    const std::string word = prose.substr(start, end - start);
    if (word.size() == 1 && std::isupper(static_cast<unsigned char>(word[0]))) {
        if (word == "A" && isArticle(prose, start, end)) {
            return word;
        }
        const KeyInfo* key = layout.findById(std::string(1, static_cast<char>(std::tolower(static_cast<unsigned char>(word[0])))));
        return key ? keyName(*key) : word;
    }
    std::string lower = word;
    for (char& c : lower) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    std::string plural;
    if (lower.size() > 1 && lower.back() == 's') {
        plural = "s";
        lower.pop_back();
    }
    if (lower != "semicolon" && lower != "comma" && lower != "period") {
        return word;
    }
    const KeyInfo* key = layout.findById(lower);
    if (!key) {
        return word;
    }
    std::string name = keyName(*key);
    if (std::isupper(static_cast<unsigned char>(word[0])) && !name.empty() && std::islower(static_cast<unsigned char>(name[0]))) {
        name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    }
    return name + plural;
}

std::string translateProse(const std::string& prose, const KeyboardLayout& layout) {
    std::string out;
    for (std::size_t i = 0; i < prose.size();) {
        if (!isAsciiLetter(prose[i])) {
            out += prose[i++];
            continue;
        }
        std::size_t end = i;
        while (end < prose.size() && isAsciiLetter(prose[end])) {
            ++end;
        }
        out += translateWord(prose, i, end, layout);
        i = end;
    }
    return out;
}

}  // namespace

std::string keyName(const KeyInfo& key, bool shifted) {
    const char32_t glyph = shifted ? key.shifted : key.base;
    if (const char* word = punctuationWord(glyph)) {
        return word;
    }
    return shifted ? toUtf8(glyph) : key.label;
}

std::vector<domain::Lesson> localizeLessons(const std::vector<domain::Lesson>& lessons, const KeyboardLayout& layout) {
    if (&layout == &KeyboardLayout::usQwerty()) {
        return lessons;
    }
    const auto table = glyphTable(layout);
    std::vector<domain::Lesson> out = lessons;
    for (domain::Lesson& lesson : out) {
        if (lesson.unitId != kPositionalUnit) {
            continue;
        }
        lesson.title = translateProse(lesson.title, layout);
        lesson.instruction = translateProse(lesson.instruction, layout);
        lesson.fingerGuidance = translateProse(lesson.fingerGuidance, layout);
        for (domain::LessonScreen& screen : lesson.screens) {
            screen.instruction = translateProse(screen.instruction, layout);
            screen.text = translateText(screen.text, table);
        }
    }
    return out;
}

LayoutLessonRepository::LayoutLessonRepository(std::shared_ptr<const LessonRepository> base, const KeyboardLayout& layout)
    : base_(std::move(base)) {
    setLayout(layout);
}

void LayoutLessonRepository::setLayout(const KeyboardLayout& layout) {
    localized_ = base_ ? localizeLessons(base_->lessons(), layout) : std::vector<domain::Lesson>{};
}

}  // namespace typing::application
