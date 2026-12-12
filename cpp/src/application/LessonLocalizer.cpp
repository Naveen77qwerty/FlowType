#include "application/LessonLocalizer.h"

#include "application/Utf8.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <set>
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

/// The words English text on screens marked naturalText is made of, in the order they appear: replacement words for a
/// layout that cannot type some of them yet.
std::vector<std::string> courseVocabulary(const std::vector<domain::Lesson>& lessons) {
    std::vector<std::string> words;
    std::set<std::string> seen;
    for (const domain::Lesson& lesson : lessons) {
        for (const domain::LessonScreen& screen : lesson.screens) {
            // Personalized-practice passages are skipped: their fallback text mixes in drill words that are not English.
            if (!screen.naturalText || screen.kind == domain::LessonScreenKind::PersonalizedPractice) {
                continue;
            }
            std::string word;
            for (std::size_t i = 0; i <= screen.text.size(); ++i) {
                const char c = i < screen.text.size() ? screen.text[i] : ' ';
                if (c >= 'a' && c <= 'z') {
                    word += c;
                } else {
                    if (word.size() >= 2 && seen.insert(word).second) {
                        words.push_back(word);
                    }
                    word.clear();
                }
            }
        }
    }
    return words;
}

bool isAsciiLetter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 && static_cast<unsigned char>(c) < 0x80; }

/// Whether every letter of `word`, as a glyph of `layout`, is on a position the lesson has taught.
bool typableOnTaughtKeys(const std::string& word, const KeyboardLayout& layout, const std::set<std::string>& taught) {
    return std::all_of(word.begin(), word.end(), [&](char letter) {
        const std::string position = layout.keyId(static_cast<char32_t>(static_cast<unsigned char>(letter)));
        return !position.empty() && taught.count(position) > 0;
    });
}

/// Text that is ordinary language, not a key drill. Letters are kept as the glyphs they are, so English stays
/// English: a word is typed as written wherever its letters sit on `layout`, as long as every one of them is on a key
/// the lesson has taught. A word that is not typable yet is swapped for a typable word of the course (of about the same
/// length), and when there is none the word is typed by position, like a drill. Everything that is not a letter
/// (spaces, punctuation) is translated by position, as in drills. On a layout whose letters are in the US positions,
/// every word is typable and the text comes back as written.
std::string translateNaturalText(const std::string& text, const std::unordered_map<char32_t, char32_t>& table,
                                 const KeyboardLayout& layout, const std::set<std::string>& taught,
                                 const std::vector<std::string>& vocabulary) {
    std::vector<const std::string*> typable;
    for (const std::string& word : vocabulary) {
        if (typableOnTaughtKeys(word, layout, taught)) {
            typable.push_back(&word);
        }
    }
    const auto positional = [&table](const std::string& piece) { return translateText(piece, table); };

    std::string out;
    std::size_t wordIndex = 0;
    for (std::size_t i = 0; i < text.size();) {
        if (!isAsciiLetter(text[i])) {
            const std::size_t start = i;
            while (i < text.size() && !isAsciiLetter(text[i])) {
                ++i;
            }
            out += positional(text.substr(start, i - start));
            continue;
        }
        const std::size_t start = i;
        while (i < text.size() && isAsciiLetter(text[i])) {
            ++i;
        }
        const std::string word = text.substr(start, i - start);
        ++wordIndex;
        if (typableOnTaughtKeys(word, layout, taught)) {
            out += word;
            continue;
        }
        // The closest lengths first; the word index rotates through them so a list does not repeat one word.
        std::size_t best = word.size();
        std::vector<const std::string*> closest;
        for (const std::string* candidate : typable) {
            const std::size_t gap = candidate->size() > word.size() ? candidate->size() - word.size() : word.size() - candidate->size();
            if (closest.empty() || gap < best) {
                best = gap;
                closest = {candidate};
            } else if (gap == best) {
                closest.push_back(candidate);
            }
        }
        if (closest.empty()) {
            out += positional(word);
            continue;
        }
        std::string replacement = *closest[(wordIndex * 7 + word.size()) % closest.size()];
        if (std::isupper(static_cast<unsigned char>(word[0]))) {
            replacement[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(replacement[0])));
        }
        out += replacement;
    }
    return out;
}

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
    const std::vector<std::string> vocabulary = courseVocabulary(lessons);
    std::vector<domain::Lesson> out = lessons;
    for (domain::Lesson& lesson : out) {
        if (lesson.unitId != kPositionalUnit) {
            continue;
        }
        std::set<std::string> taught(lesson.targetKeys.begin(), lesson.targetKeys.end());
        taught.insert(lesson.previouslyLearnedKeys.begin(), lesson.previouslyLearnedKeys.end());
        taught.insert("space");
        lesson.title = translateProse(lesson.title, layout);
        lesson.instruction = translateProse(lesson.instruction, layout);
        lesson.fingerGuidance = translateProse(lesson.fingerGuidance, layout);
        for (domain::LessonScreen& screen : lesson.screens) {
            screen.instruction = translateProse(screen.instruction, layout);
            screen.text = screen.naturalText ? translateNaturalText(screen.text, table, layout, taught, vocabulary)
                                             : translateText(screen.text, table);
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
