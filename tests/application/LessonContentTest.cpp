#include "application/KeyboardLayout.h"
#include "domain/Lesson.h"
#include "infrastructure/JsonLessonContentRepository.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <set>
#include <string>
#include <unordered_map>

using typing::application::KeyboardLayout;
using typing::domain::Lesson;
using typing::domain::LessonScreenKind;

namespace {

/// Decodes UTF-8 into code points (lesson text is plain ASCII today, but stay correct).
std::u32string decode(const std::string& utf8) {
    std::u32string out;
    for (std::size_t i = 0; i < utf8.size();) {
        const auto b = static_cast<unsigned char>(utf8[i]);
        char32_t cp = b;
        std::size_t extra = 0;
        if (b >= 0xF0) { cp = b & 0x07U; extra = 3; }
        else if (b >= 0xE0) { cp = b & 0x0FU; extra = 2; }
        else if (b >= 0xC0) { cp = b & 0x1FU; extra = 1; }
        for (std::size_t k = 1; k <= extra && i + k < utf8.size(); ++k) {
            cp = (cp << 6) | (static_cast<unsigned char>(utf8[i + k]) & 0x3FU);
        }
        out.push_back(cp);
        i += extra + 1;
    }
    return out;
}

/// Lesson content may only type keys the learner has been taught (target + previous + space).
void checkTextUsesTaughtKeys(const Lesson& lesson, const std::string& screenId, const std::string& text) {
    const auto& layout = KeyboardLayout::usQwerty();
    std::set<std::string> allowed(lesson.targetKeys.begin(), lesson.targetKeys.end());
    allowed.insert(lesson.previouslyLearnedKeys.begin(), lesson.previouslyLearnedKeys.end());
    allowed.insert("space");
    for (const char32_t cp : decode(text)) {
        const auto* key = layout.find(cp);
        if (!key) {
            std::cerr << lesson.id << "/" << screenId << ": no key for code point " << static_cast<unsigned>(cp) << "\n";
            assert(false);
        }
        if (!allowed.count(key->id) || (layout.needsShift(cp) && !allowed.count("shift"))) {
            std::cerr << lesson.id << "/" << screenId << ": types '" << key->id
                      << "' which this lesson has not taught\n";
            assert(false);
        }
    }
}

void testCourseContent() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    typing::infrastructure::JsonLessonContentRepository repo(path);
    const auto& lessons = repo.lessons();
    assert(!lessons.empty());

    std::unordered_map<std::string, int> orderById;
    for (const Lesson& lesson : lessons) {
        orderById[lesson.id] = lesson.order;
    }

    for (const Lesson& lesson : lessons) {
        // Reviews only cover lessons that come before them.
        for (const auto& reviewed : lesson.reviewOf) {
            assert(orderById.at(reviewed) < lesson.order);
        }
        // Key ids named by the lesson exist on the keyboard (or are Shift).
        const auto& layout = KeyboardLayout::usQwerty();
        auto knownKey = [&layout](const std::string& id) {
            if (id == "shift") return true;
            for (const auto& key : layout.keys()) {
                if (key.id == id) return true;
            }
            return false;
        };
        for (const auto& id : lesson.targetKeys) { assert(knownKey(id)); }
        for (const auto& id : lesson.previouslyLearnedKeys) { assert(knownKey(id)); }

        for (const auto& screen : lesson.screens) {
            if (!screen.targetKey.empty()) {
                assert(knownKey(screen.targetKey));
                // A find screen that says "Hold Shift" must ask for the Shift character, or the bare key passes.
                const bool saysShift = screen.instruction.find("Hold Shift") != std::string::npos;
                if (saysShift != screen.targetShifted) {
                    std::fprintf(stderr, "%s/%s: 'Hold Shift' instruction and targetShifted disagree\n",
                                 lesson.id.c_str(), screen.id.c_str());
                }
                assert(saysShift == screen.targetShifted);
            }
            switch (screen.kind) {
                case LessonScreenKind::Typing:
                case LessonScreenKind::TimedTest:
                case LessonScreenKind::PersonalizedPractice:
                    checkTextUsesTaughtKeys(lesson, screen.id, screen.text);
                    break;
                default:
                    break;
            }
        }
    }
}

}  // namespace

int main() {
    testCourseContent();
    return 0;
}
