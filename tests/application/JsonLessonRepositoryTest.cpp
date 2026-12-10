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

    assert(repo->lessons().size() == 6);
    assert(repo->lessons().front().id == "home-fj-space");
    assert(repo->lessons().front().targetKeys.size() == 3);

    const auto review = repo->lessons().at(4);
    assert(review.id == "home-row-review");
    assert(repo->lessons().back().id == "shift-capitalization");
    assert(review.kind == LessonKind::CumulativeReview);
    assert(review.reviewOf.size() >= 4);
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

}  // namespace

int main() {
    testLoadsStarterCurriculum();
    testParsesValidLessonSet();
    testReturnsLessonsInCurriculumOrder();
    testRejectsDuplicateLessonIds();
    testRejectsUnknownReviewReferences();
    testRejectsMissingRequiredFields();
    return 0;
}
