#include "application/KeyboardLayout.h"
#include "application/LessonLocalizer.h"
#include "application/Utf8.h"
#include "infrastructure/JsonLessonContentRepository.h"

#include <cassert>
#include <cstdio>
#include <memory>
#include <regex>
#include <set>
#include <string>
#include <vector>

using typing::application::fromUtf8;
using typing::application::KeyboardLayout;
using typing::application::LayoutLessonRepository;
using typing::application::localizeLessons;
using typing::domain::Lesson;
using typing::infrastructure::JsonLessonContentRepository;

namespace {

std::shared_ptr<JsonLessonContentRepository> loadLessons() {
    return std::make_shared<JsonLessonContentRepository>(std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json");
}

const Lesson &lessonById(const std::vector<Lesson> &lessons, const std::string &id) {
    for (const Lesson &lesson : lessons) {
        if (lesson.id == id) {
            return lesson;
        }
    }
    assert(false && "no such lesson");
    return lessons.front();
}

const typing::domain::LessonScreen &screenById(const Lesson &lesson, const std::string &id) {
    for (const auto &screen : lesson.screens) {
        if (screen.id == id) {
            return screen;
        }
    }
    assert(false && "no such screen");
    return lesson.screens.front();
}

bool sameText(const Lesson &a, const Lesson &b) {
    if (a.title != b.title || a.instruction != b.instruction || a.fingerGuidance != b.fingerGuidance ||
        a.screens.size() != b.screens.size() || a.targetKeys != b.targetKeys) {
        return false;
    }
    for (std::size_t i = 0; i < a.screens.size(); ++i) {
        if (a.screens[i].instruction != b.screens[i].instruction || a.screens[i].text != b.screens[i].text ||
            a.screens[i].targetKey != b.screens[i].targetKey) {
            return false;
        }
    }
    return true;
}

void testUsAndLaterCoursesComeBackAsWritten() {
    const auto repo = loadLessons();
    const auto &written = repo->lessons();
    const auto us = localizeLessons(written, KeyboardLayout::usQwerty());
    for (std::size_t i = 0; i < written.size(); ++i) {
        assert(sameText(written[i], us[i]));
    }
    // The punctuation course is not position-based: it is untouched on every layout.
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        const auto localized = localizeLessons(written, *layout);
        assert(localized.size() == written.size());
        for (std::size_t i = 0; i < written.size(); ++i) {
            if (written[i].unitId != "learn-the-keys-1") {
                assert(sameText(written[i], localized[i]));
            }
        }
    }
}

/// The rule of the plan: whatever the layout, a lesson types only the keys at the positions it has taught. Drills type
/// the same positions as the US text; natural text keeps its words, so only the taught-keys rule is left for it.
void testEveryLayoutTeachesOnlyTaughtPositions() {
    const auto repo = loadLessons();
    const auto &written = repo->lessons();
    const KeyboardLayout &us = KeyboardLayout::usQwerty();
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        const auto localized = localizeLessons(written, *layout);
        for (std::size_t i = 0; i < written.size(); ++i) {
            const Lesson &before = written[i];
            const Lesson &after = localized[i];
            assert(before.id == after.id && before.targetKeys == after.targetKeys && before.screens.size() == after.screens.size());
            if (before.unitId != "learn-the-keys-1") {
                continue;
            }
            std::set<std::string> taught(before.targetKeys.begin(), before.targetKeys.end());
            taught.insert(before.previouslyLearnedKeys.begin(), before.previouslyLearnedKeys.end());
            taught.insert("space");
            for (std::size_t s = 0; s < before.screens.size(); ++s) {
                const auto original = fromUtf8(before.screens[s].text);
                const auto translated = fromUtf8(after.screens[s].text);
                if (!before.screens[s].naturalText) {
                    assert(original.size() == translated.size());
                }
                for (std::size_t c = 0; c < translated.size(); ++c) {
                    if (!before.screens[s].naturalText && us.keyId(original[c]) != layout->keyId(translated[c])) {
                        std::fprintf(stderr, "%s %s/%s char %zu: position changed\n", layout->id().c_str(), before.id.c_str(),
                                     before.screens[s].id.c_str(), c);
                        assert(false);
                    }
                    if (layout->find(translated[c]) == nullptr || taught.count(layout->keyId(translated[c])) == 0) {
                        std::fprintf(stderr, "%s %s/%s char %zu: U+%04X is not on a taught key\n", layout->id().c_str(),
                                     before.id.c_str(), before.screens[s].id.c_str(), c, static_cast<unsigned>(translated[c]));
                        assert(false);
                    }
                }
            }
        }
    }
}

void testDvorakTeachesTheHomeKeysUnderTheIndexFingers() {
    const auto repo = loadLessons();
    const auto lessons = localizeLessons(repo->lessons(), KeyboardLayout::byId("dvorak"));
    const Lesson &first = lessonById(lessons, "lk1-01-j-f-space");
    assert(first.title == "H, U, and Space");  // J and F positions, as the doc's worked example says (with J first)
    assert(first.fingerGuidance.find("left index finger on U and your right index finger on H") != std::string::npos);
    assert(screenById(first, "03-first-j").text == "hhhhhhhh");
    assert(screenById(first, "05-first-f").text == "uuuuuuuu");
    assert(screenById(first, "02-find-j").instruction.find("right index finger to press the H key") != std::string::npos);
    assert(screenById(first, "02-find-j").targetKey == "j");  // the position, not the glyph
}

void testQwertzSwapsYAndZInTheirChapters() {
    const auto repo = loadLessons();
    const auto lessons = localizeLessons(repo->lessons(), KeyboardLayout::byId("de"));
    assert(lessonById(lessons, "lk1-14-q-y-p").title == "Q, Z, and P");
    assert(lessonById(lessons, "lk1-15-z-enter").title == "Y and Enter");
}

void testTheSemicolonKeyIsNamedByWhatSitsThere() {
    const auto repo = loadLessons();
    const auto spanish = localizeLessons(repo->lessons(), KeyboardLayout::byId("es"));
    assert(lessonById(spanish, "lk1-13-w-x-semicolon").title == "W, X, and Ñ");
    assert(lessonById(spanish, "lk1-16-wrap-up").fingerGuidance.find("J K L Ñ") != std::string::npos);
    // Italian puts ò on that key (ç is only its shifted side): the lesson names the letter, in capitals.
    const auto italian = localizeLessons(repo->lessons(), KeyboardLayout::byId("it"));
    assert(lessonById(italian, "lk1-13-w-x-semicolon").title == "W, X, and Ò");
    // The comma and period positions match US, so their lessons read the same.
    assert(sameText(lessonById(repo->lessons(), "lk1-10-period-comma"), lessonById(spanish, "lk1-10-period-comma")));
}

/// "A" at the start of a sentence is English, not the A key: such sentences keep their "A" on layouts where the A position holds another letter.
void testTheArticleAIsNotAKey() {
    const auto repo = loadLessons();
    const std::regex article(R"((^|[.!?:] )A )");
    const auto count = [&](const Lesson &lesson) {
        std::size_t total = 0;
        std::vector<std::string> prose{lesson.title, lesson.instruction, lesson.fingerGuidance};
        for (const auto &screen : lesson.screens) {
            prose.push_back(screen.instruction);
        }
        for (const std::string &text : prose) {
            total += static_cast<std::size_t>(std::distance(std::sregex_iterator(text.begin(), text.end(), article), std::sregex_iterator()));
        }
        return total;
    };
    std::size_t seenInCourse = 0;
    for (const char *id : {"tr-f", "he", "dvorak"}) {  // layouts where the A position holds another letter
        const auto localized = localizeLessons(repo->lessons(), KeyboardLayout::byId(id));
        for (std::size_t i = 0; i < localized.size(); ++i) {
            const std::size_t before = count(repo->lessons()[i]);
            assert(count(localized[i]) == before);
            seenInCourse += before;
        }
    }
    assert(seenInCourse > 0);  // the course does contain such sentences, so this test is checking something
    const auto turkishF = localizeLessons(repo->lessons(), KeyboardLayout::byId("tr-f"));
    const Lesson &first = lessonById(turkishF, "lk1-01-j-f-space");
    assert(screenById(first, "16-mixed-2").instruction.rfind("A last pass.", 0) == 0);
}

/// Words and sentences stay English where the learner can type them: on QWERTZ a word with a Y waits until the key
/// that types Y has been taught, instead of turning into "zou".
void testNaturalTextKeepsItsWordsWhereTheyCanBeTyped() {
    const auto repo = loadLessons();
    const auto &written = repo->lessons();
    const auto german = localizeLessons(written, KeyboardLayout::byId("de"));

    // Chapter 14 teaches the key that types Z on QWERTZ, not yet the one that types Y: no Y in its word lists, and the
    // words that can stay do stay.
    const Lesson &chapter14 = lessonById(german, "lk1-14-q-y-p");
    const Lesson &writtenChapter14 = lessonById(written, "lk1-14-q-y-p");
    bool sawNaturalScreen = false;
    for (std::size_t s = 0; s < chapter14.screens.size(); ++s) {
        if (!chapter14.screens[s].naturalText) {
            continue;
        }
        sawNaturalScreen = true;
        assert(chapter14.screens[s].text.find('y') == std::string::npos);
    }
    assert(sawNaturalScreen);
    assert(screenById(chapter14, "15-words-1").text.find("panel") == 0);  // "panel" has no Y: kept as written
    assert(screenById(writtenChapter14, "15-words-1").text.find("jelly") != std::string::npos);  // the US text has Y words

    // The drills of the same chapter still teach the key by position: Y is where QWERTZ prints Z.
    assert(screenById(chapter14, "07-first-y").text.find('z') != std::string::npos);

    // Once the keys are taught every word is as written. (The semicolon key is the one difference: it types ö.)
    for (const char *id : {"lk1-16-wrap-up", "lk1-18-assessment-1"}) {
        const Lesson &after = lessonById(german, id);
        const Lesson &before = lessonById(written, id);
        for (std::size_t s = 0; s < before.screens.size(); ++s) {
            if (before.screens[s].naturalText) {
                std::string expected;
                for (const char c : before.screens[s].text) {
                    expected += c == ';' ? std::string("ö") : std::string(1, c);
                }
                assert(after.screens[s].text == expected);
            }
        }
    }

    // A layout whose letters are on the US positions never changes a word: only the semicolon key's glyph differs.
    const auto spanish = localizeLessons(written, KeyboardLayout::byId("es"));
    for (std::size_t i = 0; i < written.size(); ++i) {
        for (std::size_t s = 0; s < written[i].screens.size(); ++s) {
            if (written[i].unitId != "learn-the-keys-1" || !written[i].screens[s].naturalText) {
                continue;
            }
            std::string expected;
            for (const char c : written[i].screens[s].text) {
                expected += c == ';' ? std::string("ñ") : std::string(1, c);
            }
            assert(spanish[i].screens[s].text == expected);
        }
    }

    // Dvorak moves nearly every letter, yet an early chapter reads as English words (typable with the keys taught so
    // far) rather than as gibberish, and a late one is as written.
    const auto dvorak = localizeLessons(written, KeyboardLayout::byId("dvorak"));
    assert(screenById(lessonById(dvorak, "lk1-13-w-x-semicolon"), "14-words-1").text.find("view") != std::string::npos);
    assert(screenById(lessonById(dvorak, "lk1-16-wrap-up"), "05-words-a").text == screenById(lessonById(written, "lk1-16-wrap-up"), "05-words-a").text);
}

void testLayoutLessonRepositorySwitchesLayout() {
    const auto base = loadLessons();
    LayoutLessonRepository repo(base, KeyboardLayout::byId("dvorak"));
    assert(screenById(repo.lessons().front(), "03-first-j").text == "hhhhhhhh");
    repo.setLayout(KeyboardLayout::usQwerty());
    assert(screenById(repo.lessons().front(), "03-first-j").text == "jjjjjjjj");
    assert(LayoutLessonRepository(nullptr, KeyboardLayout::usQwerty()).lessons().empty());
}

void testKeyNames() {
    const KeyboardLayout &us = KeyboardLayout::usQwerty();
    assert(typing::application::keyName(*us.findById("j")) == "J");
    assert(typing::application::keyName(*us.findById("semicolon")) == "semicolon");
    assert(typing::application::keyName(*us.findById("semicolon"), true) == "colon");
    assert(typing::application::keyName(*us.findById("1")) == "1");
    assert(typing::application::keyName(*KeyboardLayout::byId("es").findById("semicolon")) == "Ñ");
    assert(typing::application::keyName(*KeyboardLayout::byId("dvorak").findById("w")) == "comma");
}

}  // namespace

int main() {
    testUsAndLaterCoursesComeBackAsWritten();
    testEveryLayoutTeachesOnlyTaughtPositions();
    testDvorakTeachesTheHomeKeysUnderTheIndexFingers();
    testQwertzSwapsYAndZInTheirChapters();
    testTheSemicolonKeyIsNamedByWhatSitsThere();
    testTheArticleAIsNotAKey();
    testNaturalTextKeepsItsWordsWhereTheyCanBeTyped();
    testLayoutLessonRepositorySwitchesLayout();
    testKeyNames();
    return 0;
}
