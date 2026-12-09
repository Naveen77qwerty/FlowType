#include "infrastructure/JsonPracticeContentRepository.h"

#include <cassert>
#include <stdexcept>
#include <string>

using typing::application::PracticeFilter;
using typing::domain::PracticeDifficulty;
using typing::infrastructure::JsonPracticeContentRepository;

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

void testLoadsBundledPracticePrompts() {
    const std::string path = std::string(TYPING_RESOURCES_DIR) + "/practice/prompts.json";
    JsonPracticeContentRepository repo(path, 7ULL);

    assert(repo.allPrompts().size() >= 10);
    assert(repo.categories().size() >= 3);

    PracticeFilter easyFilter;
    easyFilter.difficulty = PracticeDifficulty::Easy;
    const auto easyPrompt = repo.nextPrompt(easyFilter);
    assert(easyPrompt.has_value());
    assert(easyPrompt->difficulty == PracticeDifficulty::Easy);
    assert(!easyPrompt->text.empty());
}

void testMissingFileProducesUsefulError() {
    const std::string msg = expectRuntimeError([]() {
        JsonPracticeContentRepository repo("/nonexistent/path/prompts.json");
    });
    assert(msg.find("Failed to open") != std::string::npos);
    assert(msg.find("prompts.json") != std::string::npos);
}

void testValidationErrors() {
    const std::string badJsonMsg = expectRuntimeError([]() {
        (void)JsonPracticeContentRepository::parseJson("{not valid json");
    });
    assert(badJsonMsg.find("Malformed practice JSON") != std::string::npos);

    const std::string emptyArrMsg = expectRuntimeError([]() {
        (void)JsonPracticeContentRepository::parseJson(R"({"prompts": []})");
    });
    assert(emptyArrMsg.find("empty") != std::string::npos);

    const std::string dupIdMsg = expectRuntimeError([]() {
        (void)JsonPracticeContentRepository::parseJson(R"({
            "prompts": [
                {"id": "dup", "category": "everyday", "difficulty": "easy", "text": "One."},
                {"id": "dup", "category": "everyday", "difficulty": "easy", "text": "Two."}
            ]
        })");
    });
    assert(dupIdMsg.find("Duplicate") != std::string::npos);

    const std::string badDiffMsg = expectRuntimeError([]() {
        (void)JsonPracticeContentRepository::parseJson(R"({
            "prompts": [
                {"id": "x1", "category": "everyday", "difficulty": "expert", "text": "One."}
            ]
        })");
    });
    assert(badDiffMsg.find("difficulty") != std::string::npos);
    assert(badDiffMsg.find("x1") != std::string::npos);
}

}  // namespace

int main() {
    testLoadsBundledPracticePrompts();
    testMissingFileProducesUsefulError();
    testValidationErrors();
    return 0;
}
