#include "infrastructure/JsonLessonContentRepository.h"
#include "application/LessonRepository.h"

#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>

using typing::domain::LessonKind;
using typing::infrastructure::JsonLessonContentRepository;

namespace {

template <typename Fn>
std::string expectRuntimeError(Fn&& fn) {
    try {
        fn();
    } catch (const std::runtime_error& ex) {
        return ex.what();
    }
    assert(false && "Expected std::runtime_error");
    return {};
}

void testLoadsStarterCurriculum() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/lessons/foundation.json";
    std::unique_ptr<typing::application::LessonRepository> repo =
        std::make_unique<JsonLessonContentRepository>(path);

    // Course 1 (18 lessons) and Course 2 (10 lessons).
    assert(repo->lessons().size() == 28);
    assert(repo->lessons().front().id == "lk1-01-j-f-space");
    assert(repo->lessons().front().targetKeys.size() == 3);
    assert(repo->lessons().back().id == "lk2-28-assessment-2");
    assert(repo->lessons().back().kind == LessonKind::Assessment);

    const auto& review = repo->lessons().at(4);
    assert(review.id == "lk1-05-review-1");
    assert(review.kind == LessonKind::CumulativeReview);
    assert(review.reviewOf.size() == 4);
    assert(repo->lessons().at(17).kind == LessonKind::Assessment);
    assert(!repo->lessons().front().chapterTitle.empty());
}

void testParsesValidLessonSet() {
    const auto lessons = JsonLessonContentRepository::parseJson(R"({
        "schemaVersion": 1,
        "lessons": [{
            "id": "intro-fj",
            "title": "Meet F and J",
            "order": 1,
            "kind": "focusedPractice",
            "targetKeys": ["f", "j"],
            "previouslyLearnedKeys": [],
            "instruction": "Rest your index fingers on F and J.",
            "fingerGuidance": "Use the left and right index fingers.",
            "screens": [
                {"id": "position", "kind": "instruction", "instruction": "Find the home keys."},
                {"id": "drill", "kind": "typing", "instruction": "Type the pattern.", "text": "fff jjj fj jf"}
            ],
            "completion": {"minimumAccuracyPercent": 85, "minimumTypingScreens": 1},
            "reviewOf": []
        }]
    })");

    assert(lessons.size() == 1);
    assert(lessons.front().targetKeys.size() == 2);
    assert(lessons.front().screens.size() == 2);
    assert(lessons.front().screens.back().text == "fff jjj fj jf");
    assert(lessons.front().completion.minimumAccuracyPercent == 85);
}

void testReturnsLessonsInCurriculumOrder() {
    const auto lessons = JsonLessonContentRepository::parseJson(R"({
        "schemaVersion": 1,
        "lessons": [
            {"id":"second","title":"Second","order":2,"kind":"instruction","targetKeys":["j"],"previouslyLearnedKeys":["f"],"instruction":"Learn J.","fingerGuidance":"Right index finger.","screens":[{"id":"s1","kind":"instruction","instruction":"Find J."}],"completion":{"minimumAccuracyPercent":0,"minimumTypingScreens":0},"reviewOf":[]},
            {"id":"first","title":"First","order":1,"kind":"instruction","targetKeys":["f"],"previouslyLearnedKeys":[],"instruction":"Learn F.","fingerGuidance":"Left index finger.","screens":[{"id":"s1","kind":"instruction","instruction":"Find F."}],"completion":{"minimumAccuracyPercent":0,"minimumTypingScreens":0},"reviewOf":[]}
        ]
    })");

    assert(lessons.size() == 2);
    assert(lessons[0].id == "first");
    assert(lessons[1].id == "second");
}

void testRejectsDuplicateLessonIds() {
    const std::string error = expectRuntimeError([]() {
        (void)JsonLessonContentRepository::parseJson(R"({
            "schemaVersion": 1,
            "lessons": [
                {"id":"same","title":"One","order":1,"kind":"instruction","targetKeys":["f"],"previouslyLearnedKeys":[],"instruction":"Learn F.","fingerGuidance":"Left index finger.","screens":[{"id":"s1","kind":"instruction","instruction":"Find F."}],"completion":{"minimumAccuracyPercent":0,"minimumTypingScreens":0},"reviewOf":[]},
                {"id":"same","title":"Two","order":2,"kind":"instruction","targetKeys":["j"],"previouslyLearnedKeys":["f"],"instruction":"Learn J.","fingerGuidance":"Right index finger.","screens":[{"id":"s1","kind":"instruction","instruction":"Find J."}],"completion":{"minimumAccuracyPercent":0,"minimumTypingScreens":0},"reviewOf":[]}
            ]
        })");
    });
    assert(error.find("Duplicate lesson id") != std::string::npos);
}

void testRejectsUnknownReviewReferences() {
    const std::string error = expectRuntimeError([]() {
        (void)JsonLessonContentRepository::parseJson(R"({
            "schemaVersion": 1,
            "lessons": [{
                "id":"review-1","title":"Review","order":1,"kind":"cumulativeReview",
                "targetKeys":["f"],"previouslyLearnedKeys":[],"instruction":"Review F.",
                "fingerGuidance":"Use left index finger.",
                "screens":[{"id":"drill","kind":"typing","instruction":"Type F.","text":"fff"}],
                "completion":{"minimumAccuracyPercent":80,"minimumTypingScreens":1},
                "reviewOf":["missing-lesson"]
            }]
        })");
    });
    assert(error.find("Unknown lesson in reviewOf") != std::string::npos);
    assert(error.find("missing-lesson") != std::string::npos);
}

void testRejectsMissingRequiredFields() {
    const std::string error = expectRuntimeError([]() {
        (void)JsonLessonContentRepository::parseJson(R"({
            "schemaVersion": 1,
            "lessons": [{"id":"incomplete","order":1}]
        })");
    });
    assert(error.find("title") != std::string::npos);
    assert(error.find("incomplete") != std::string::npos);
}

std::string lessonWithScreen(const std::string& screenJson, int typingScreens = 0) {
    return R"({"schemaVersion":1,"lessons":[{"id":"l1","title":"T","order":1,"chapterId":"c1","chapterTitle":"Chapter",
        "kind":"focusedPractice","targetKeys":["f"],"previouslyLearnedKeys":[],"instruction":"I.","fingerGuidance":"G.",
        "screens":[)" + screenJson + R"(],
        "completion":{"minimumAccuracyPercent":80,"minimumTypingScreens":)" + std::to_string(typingScreens) + R"(},"reviewOf":[]}]})";
}

void testParsesNewScreenKindsAndFields() {
    const auto lessons = JsonLessonContentRepository::parseJson(lessonWithScreen(R"(
        {"id":"find","kind":"instruction","instruction":"Press F.","targetKey":"f"},
        {"id":"bang","kind":"instruction","instruction":"Type !.","targetKey":"1","targetShifted":true},
        {"id":"tiles","kind":"typing","instruction":"Type.","text":"fff jjj fff jjj fff jjj fff","presentation":"tiles"},
        {"id":"enter","kind":"typing","instruction":"Type.","text":"fj\nfj\t","presentation":"fallingWords"},
        {"id":"write","kind":"freeResponse","instruction":"Write.","minimumWords":50},
        {"id":"test","kind":"timedTest","instruction":"Go.","text":"fff jjj","timeLimitSeconds":60},
        {"id":"mine","kind":"personalizedPractice","instruction":"Weak keys.","text":"fff jjj"})", 2));
    auto screens = lessons.front().screens;
    assert(lessons.front().chapterId == "c1");
    assert(lessons.front().chapterTitle == "Chapter");
    assert(screens[0].targetKey == "f" && !screens[0].targetShifted);
    assert(screens[1].targetKey == "1" && screens[1].targetShifted);
    screens.erase(screens.begin() + 1);  // checked above; the rest of the test indexes the original screens
    assert(screens[1].presentation == typing::domain::TypingPresentation::Tiles);
    assert(screens[2].text == "fj\nfj\t");
    assert(screens[2].presentation == typing::domain::TypingPresentation::FallingWords);
    assert(screens[3].kind == typing::domain::LessonScreenKind::FreeResponse);
    assert(screens[3].minimumWords == 50);
    assert(screens[4].timeLimitSeconds == 60);
    assert(!screens[3].isAccuracyGated() && !screens[4].isAccuracyGated() && !screens[5].isAccuracyGated());
    assert(screens[1].isAccuracyGated());
}

void testRejectsInvalidNewFields() {
    auto fails = [](const std::string& json, const std::string& expected) {
        const std::string error = expectRuntimeError([&]() { (void)JsonLessonContentRepository::parseJson(json); });
        assert(error.find(expected) != std::string::npos);
    };
    fails(lessonWithScreen(R"({"id":"w","kind":"freeResponse","instruction":"Write."})"), "minimumWords");
    fails(lessonWithScreen(R"({"id":"t","kind":"timedTest","instruction":"Go.","text":"fff"})"), "timeLimitSeconds");
    fails(lessonWithScreen(R"({"id":"t","kind":"typing","instruction":"Go.","text":"fff","presentation":"spin"})", 1),
          "unknown presentation");
    fails(lessonWithScreen(R"({"id":"i","kind":"typing","instruction":"Go.","text":"fff","targetKey":"f"})", 1),
          "targetKey");
    fails(lessonWithScreen(R"({"id":"i","kind":"instruction","instruction":"Go.","minimumWords":5})"), "minimumWords");
    fails(lessonWithScreen(R"({"id":"i","kind":"instruction","instruction":"Go.","targetShifted":true})"), "targetShifted");
    fails(lessonWithScreen(R"({"id":"i","kind":"instruction","instruction":"Go.","targetKey":"1","targetShifted":"yes"})"),
          "targetShifted");
    fails(R"({"schemaVersion":1,"lessons":[{"id":"l1","title":"T","order":1,"chapterId":"c1",
        "kind":"instruction","targetKeys":["f"],"previouslyLearnedKeys":[],"instruction":"I.","fingerGuidance":"G.",
        "screens":[{"id":"a","kind":"instruction","instruction":"x"}],
        "completion":{"minimumAccuracyPercent":0,"minimumTypingScreens":0},"reviewOf":[]}]})", "chapterTitle");
}

}  // namespace

int main() {
    testParsesNewScreenKindsAndFields();
    testRejectsInvalidNewFields();
    testLoadsStarterCurriculum();
    testParsesValidLessonSet();
    testReturnsLessonsInCurriculumOrder();
    testRejectsDuplicateLessonIds();
    testRejectsUnknownReviewReferences();
    testRejectsMissingRequiredFields();
    return 0;
}
