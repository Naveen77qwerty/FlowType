#include "application/SentenceGenerator.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using typing::application::GeneratedPassage;
using typing::application::SentenceFrame;
using typing::application::SentenceGenerator;
using typing::application::WordLists;
using typing::domain::PracticeDifficulty;

namespace {

constexpr PracticeDifficulty kDifficulties[] = {PracticeDifficulty::Easy, PracticeDifficulty::Medium,
                                                PracticeDifficulty::Hard};

// Choices, numbers and shared lists expand into plain text.
void testChoicesNumbersAndListsExpand() {
    SentenceGenerator generator(7, {{"t", 1, "{Red|Blue} car {#3-5} goes {*way}."}}, {{"way", {"north", "south"}}});
    const std::regex shape(R"((Red|Blue) car [345] goes (north|south)\.)");
    std::set<std::string> seen;
    for (int i = 0; i < 40; ++i) {
        const GeneratedPassage passage = generator.next("t", PracticeDifficulty::Easy);
        for (const std::string &sentence : passage.sentences) {
            assert(std::regex_match(sentence, shape));
            seen.insert(sentence);
        }
    }
    assert(seen.size() == 12);  // every combination comes up
}

// A name picked with {@...} stays the same for the whole passage, so the sentences read as one small scene.
void testPassageNamesStayTheSame() {
    SentenceGenerator generator(3, {{"t", 1, "{@name} ran home fast."}, {"t", 1, "Then {@name} slept well."}},
                                {{"name", {"Ana", "Bo", "Cy"}}});
    std::set<std::string> names;
    for (int i = 0; i < 30; ++i) {
        const GeneratedPassage passage = generator.next("t", PracticeDifficulty::Easy);
        std::set<std::string> inPassage;
        for (const char *name : {"Ana", "Bo", "Cy"}) {
            if (passage.prompt.text.find(name) != std::string::npos) {
                inPassage.insert(name);
            }
        }
        assert(inPassage.size() == 1);
        names.insert(*inPassage.begin());
    }
    assert(names.size() == 3);
}

// A {*...} list gives a fresh pick each time: two picks in a row never match.
void testFreshPicksDoNotRepeatBackToBack() {
    SentenceGenerator generator(5, {{"t", 1, "A {*colour} kite and a {*colour} boat."}},
                                {{"colour", {"red", "blue", "green"}}});
    const std::regex shape(R"(A (\w+) kite and a (\w+) boat\.)");
    for (int i = 0; i < 30; ++i) {
        for (const std::string &sentence : generator.next("t", PracticeDifficulty::Easy).sentences) {
            std::smatch match;
            assert(std::regex_match(sentence, match, shape));
            assert(match[1] != match[2]);
        }
    }
}

void testMalformedFramesAreRejected() {
    for (const char *bad : {"{a|b", "a}", "{}", "{a||b}", "{#5-3}", "{#x-3}", "{@missing}", "{*missing}", "{a|{b}}"}) {
        bool thrown = false;
        try {
            SentenceGenerator generator(1, {{"t", 1, bad}}, {{"name", {"Ana"}}});
        } catch (const std::invalid_argument &) {
            thrown = true;
        }
        assert(thrown);
    }
}

// Every frame comes up once before any frame comes up again.
void testEveryFrameComesUpBeforeAnyRepeats() {
    const std::vector<SentenceFrame> frames{{"t", 1, "One is here now, see."},
                                            {"t", 1, "Two is here now, see."},
                                            {"t", 1, "Six is here now, see."},
                                            {"t", 1, "Ten is here now, see."}};
    SentenceGenerator generator(11, frames, {});
    std::map<std::string, int> uses;
    int sentences = 0;
    while (sentences < 12) {
        for (const std::string &sentence : generator.next("t", PracticeDifficulty::Easy).sentences) {
            ++uses[sentence.substr(0, 3)];
            ++sentences;
            if (sentences % 4 == 0) {
                for (const auto &[word, count] : uses) {
                    assert(count == sentences / 4);
                }
            }
        }
    }
}

// The built-in bank: seven topics, each one asked for gets its own passage, and "any topic" goes round all of them.
void testTopicsAreListedAndRespected() {
    SentenceGenerator generator(2);
    const std::vector<std::string> expected{"everyday", "nature", "technology", "travel", "food", "science", "sport"};
    assert(generator.topics() == expected);
    for (const std::string &topic : expected) {
        assert(generator.next(topic, PracticeDifficulty::Medium).prompt.category == topic);
    }
    std::set<std::string> visited;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        visited.insert(generator.next({}, {}).prompt.category);
    }
    assert(visited.size() == expected.size());
}

bool hasAny(const std::string &text, const char *characters) {
    return text.find_first_of(characters) != std::string::npos;
}

// Easy passages are short and plain; hard ones are long and carry numbers and punctuation.
void testDifficultySetsLengthAndPunctuation() {
    SentenceGenerator generator(4);
    for (const std::string &topic : generator.topics()) {
        for (PracticeDifficulty difficulty : kDifficulties) {
            const auto band = SentenceGenerator::lengthFor(difficulty);
            std::size_t total = 0;
            int spiced = 0;
            for (int i = 0; i < 30; ++i) {
                const GeneratedPassage passage = generator.next(topic, difficulty);
                const std::string &text = passage.prompt.text;
                assert(passage.prompt.difficulty == difficulty);
                assert(passage.sentences.size() >= 2);
                assert(text.size() <= band.most);
                total += text.size();
                if (difficulty == PracticeDifficulty::Easy) {
                    assert(!hasAny(text, "0123456789;:\"()-"));
                }
                spiced += hasAny(text, "0123456789;:\"()-") ? 1 : 0;
            }
            assert(total / 30 >= band.fewest);  // the average reaches the band; one passage may fall short
            if (difficulty == PracticeDifficulty::Hard) {
                assert(spiced >= 24);
            }
        }
    }
}

// Every passage reads as clean English: plain ASCII, single spaces, no space before punctuation, sentences start with
// a capital, and "a" never comes before a vowel (nor "an" before a consonant).
void testBuiltInTextReadsCleanly() {
    SentenceGenerator generator(6);
    const std::regex aBeforeVowel(R"(\b[Aa] [aeioAEIO])");
    const std::regex anBeforeConsonant(R"(\b[Aa]n [b-df-hj-np-tv-zB-DF-HJ-NP-TV-Z])");
    for (const std::string &topic : generator.topics()) {
        for (PracticeDifficulty difficulty : kDifficulties) {
            for (int i = 0; i < 60; ++i) {
                const GeneratedPassage passage = generator.next(topic, difficulty);
                const std::string &text = passage.prompt.text;
                for (char c : text) {
                    assert(c >= ' ' && c <= '~');
                }
                assert(!hasAny(text, "{}@*#|"));
                for (const char *wrong : {"  ", " ,", " .", " ;", " :", " !", " ?"}) {
                    assert(text.find(wrong) == std::string::npos);
                }
                assert(!std::regex_search(text, aBeforeVowel) && !std::regex_search(text, anBeforeConsonant));
                for (const std::string &sentence : passage.sentences) {
                    assert(std::isupper(static_cast<unsigned char>(sentence.front())) || sentence.front() == '"');
                    const char last = sentence.back() == '"' ? sentence[sentence.size() - 2] : sentence.back();
                    assert(last == '.' || last == '!' || last == '?');
                }
            }
        }
    }
}

// A long session never sees the same passage twice, nor the same sentence within forty passages.
void testALongSessionNeverRepeats() {
    SentenceGenerator generator(1);
    for (const std::string &topic : generator.topics()) {
        for (PracticeDifficulty difficulty : kDifficulties) {
            std::set<std::string> passages;
            std::vector<std::string> recentSentences;
            for (int i = 0; i < 150; ++i) {
                const GeneratedPassage passage = generator.next(topic, difficulty);
                assert(passages.insert(passage.prompt.text).second);
                if (i < 40) {
                    for (const std::string &sentence : passage.sentences) {
                        assert(std::find(recentSentences.begin(), recentSentences.end(), sentence) ==
                               recentSentences.end());
                        recentSentences.push_back(sentence);
                    }
                }
            }
        }
    }
}

void testSameSeedGivesTheSamePassages() {
    SentenceGenerator first(9);
    SentenceGenerator second(9);
    for (int i = 0; i < 10; ++i) {
        assert(first.next({}, {}).prompt.text == second.next({}, {}).prompt.text);
    }
}

}  // namespace

int main() {
    testChoicesNumbersAndListsExpand();
    testPassageNamesStayTheSame();
    testFreshPicksDoNotRepeatBackToBack();
    testMalformedFramesAreRejected();
    testEveryFrameComesUpBeforeAnyRepeats();
    testTopicsAreListedAndRespected();
    testDifficultySetsLengthAndPunctuation();
    testBuiltInTextReadsCleanly();
    testALongSessionNeverRepeats();
    testSameSeedGivesTheSamePassages();
    return 0;
}
