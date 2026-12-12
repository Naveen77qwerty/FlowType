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

/// The rule of the plan: whatever the layout, a lesson types the keys at the positions it teaches, and nothing else.
void testEveryLayoutTeachesTheSamePositions() {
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
            for (std::size_t s = 0; s < before.screens.size(); ++s) {
                const auto original = fromUtf8(before.screens[s].text);
                const auto translated = fromUtf8(after.screens[s].text);
                assert(original.size() == translated.size());
                for (std::size_t c = 0; c < original.size(); ++c) {
                    // The same position, so the same finger; on this layout the glyph is one of its keys.
                    if (us.keyId(original[c]) != layout->keyId(translated[c])) {
                        std::fprintf(stderr, "%s %s/%s char %zu: position changed\n", layout->id().c_str(), before.id.c_str(),
                                     before.screens[s].id.c_str(), c);
                        assert(false);
                    }
                    assert(layout->find(translated[c]) != nullptr);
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
    testEveryLayoutTeachesTheSamePositions();
    testDvorakTeachesTheHomeKeysUnderTheIndexFingers();
    testQwertzSwapsYAndZInTheirChapters();
    testTheSemicolonKeyIsNamedByWhatSitsThere();
    testTheArticleAIsNotAKey();
    testLayoutLessonRepositorySwitchesLayout();
    testKeyNames();
    return 0;
}
