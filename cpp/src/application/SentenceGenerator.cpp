#include "application/SentenceGenerator.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace typing::application {

namespace {

using domain::PracticeDifficulty;

/// The frame levels a difficulty draws from; a passage opens with the last (its own level).
std::vector<int> levelsFor(PracticeDifficulty difficulty) {
    switch (difficulty) {
        case PracticeDifficulty::Easy: return {1};
        case PracticeDifficulty::Medium: return {1, 2};
        case PracticeDifficulty::Hard: return {2, 3};
    }
    return {1, 2};
}

constexpr PracticeDifficulty kDifficulties[] = {PracticeDifficulty::Easy, PracticeDifficulty::Medium,
                                                PracticeDifficulty::Hard};

/// Tries to write a sentence not given before, and a passage not given before, before settling for a repeat.
constexpr int kSentenceTries = 8;
constexpr int kPassageTries = 4;
/// Sentences that would run past the passage's length are passed over this many times before the passage ends.
constexpr int kOverlongSkips = 6;

std::invalid_argument malformed(const std::string &text, const std::string &why) {
    return std::invalid_argument("Sentence frame \"" + text + "\": " + why);
}

int parseNumber(const std::string &digits, const std::string &frame) {
    if (digits.empty() || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; })) {
        throw malformed(frame, "a number range needs whole numbers, as in {#3-12}");
    }
    return std::stoi(digits);
}

}  // namespace

SentenceGenerator::Length SentenceGenerator::lengthFor(PracticeDifficulty difficulty) {
    switch (difficulty) {
        case PracticeDifficulty::Easy: return {80, 140};
        case PracticeDifficulty::Medium: return {140, 220};
        case PracticeDifficulty::Hard: return {200, 320};
    }
    return {140, 220};
}

std::size_t SentenceGenerator::Bag::draw(std::size_t count, std::mt19937 &rng, const std::set<std::size_t> &avoid) {
    if (remaining_.empty()) {
        remaining_.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            remaining_[i] = i;
        }
        for (std::size_t i = count; i > 1; --i) {  // Fisher-Yates on mt19937's output, the same on every platform
            std::swap(remaining_[i - 1], remaining_[rng() % i]);
        }
        if (count > 1 && last_ && remaining_.back() == *last_) {
            std::swap(remaining_.back(), remaining_.front());
        }
    }
    // The next one in the bag that is not to be avoided; when all are, the next one anyway.
    std::size_t at = remaining_.size() - 1;
    for (std::size_t i = remaining_.size(); i-- > 0;) {
        if (!avoid.count(remaining_[i])) {
            at = i;
            break;
        }
    }
    const std::size_t value = remaining_[at];
    remaining_.erase(remaining_.begin() + static_cast<std::ptrdiff_t>(at));
    last_ = value;
    return value;
}

SentenceGenerator::SentenceGenerator() : SentenceGenerator(std::random_device{}()) {}

SentenceGenerator::SentenceGenerator(std::uint32_t seed, std::vector<SentenceFrame> frames, WordLists lists)
    : rng_(seed), lists_(std::move(lists)) {
    for (const SentenceFrame &source : frames) {
        Frame frame{source.topic, source.level, {}};
        const std::string &text = source.text;
        std::string literal;
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '}') {
                throw malformed(text, "a '}' with no '{' before it");
            }
            if (text[i] != '{') {
                literal += text[i];
                continue;
            }
            const std::size_t close = text.find('}', i);
            if (close == std::string::npos) {
                throw malformed(text, "a '{' that is never closed");
            }
            const std::string inside = text.substr(i + 1, close - i - 1);
            if (inside.empty() || inside.find('{') != std::string::npos) {
                throw malformed(text, "an empty or nested choice");
            }
            if (!literal.empty()) {
                frame.tokens.push_back({Token::Kind::Text, std::move(literal), {}, 0, 0});
                literal.clear();
            }
            Token token;
            if (inside[0] == '#') {
                const std::size_t dash = inside.find('-');
                if (dash == std::string::npos) {
                    throw malformed(text, "a number range needs a '-', as in {#3-12}");
                }
                token.kind = Token::Kind::Number;
                token.low = parseNumber(inside.substr(1, dash - 1), text);
                token.high = parseNumber(inside.substr(dash + 1), text);
                if (token.low > token.high) {
                    throw malformed(text, "a number range runs backwards");
                }
            } else if (inside[0] == '@' || inside[0] == '*') {
                token.kind = inside[0] == '@' ? Token::Kind::Stable : Token::Kind::Fresh;
                token.text = inside.substr(1);
                const auto list = lists_.find(token.text);
                if (list == lists_.end() || list->second.empty()) {
                    throw malformed(text, "no word list called \"" + token.text + "\"");
                }
            } else {
                token.kind = Token::Kind::Choice;
                std::size_t start = 0;
                while (true) {
                    const std::size_t bar = inside.find('|', start);
                    std::string option = inside.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
                    if (option.empty()) {
                        throw malformed(text, "an empty option");
                    }
                    token.options.push_back(std::move(option));
                    if (bar == std::string::npos) {
                        break;
                    }
                    start = bar + 1;
                }
            }
            frame.tokens.push_back(std::move(token));
            i = close;
        }
        if (!literal.empty()) {
            frame.tokens.push_back({Token::Kind::Text, std::move(literal), {}, 0, 0});
        }
        if (std::find(topics_.begin(), topics_.end(), frame.topic) == topics_.end()) {
            topics_.push_back(frame.topic);
        }
        frames_.push_back(std::move(frame));
    }
}

std::size_t SentenceGenerator::drawFrame(const std::string &topic, const std::vector<int> &levels,
                                         const std::set<std::size_t> &usedInPassage) {
    std::vector<std::size_t> pool;
    for (std::size_t i = 0; i < frames_.size(); ++i) {
        if (frames_[i].topic == topic && std::find(levels.begin(), levels.end(), frames_[i].level) != levels.end()) {
            pool.push_back(i);
        }
    }
    if (pool.empty()) {  // a topic without frames at these levels: any of its frames
        for (std::size_t i = 0; i < frames_.size(); ++i) {
            if (frames_[i].topic == topic) {
                pool.push_back(i);
            }
        }
    }
    std::string key = topic + '|';
    for (int level : levels) {
        key += std::to_string(level);
    }
    std::set<std::size_t> avoid;
    for (std::size_t i = 0; i < pool.size(); ++i) {
        if (usedInPassage.count(pool[i])) {
            avoid.insert(i);
        }
    }
    return pool[frameBags_[key].draw(pool.size(), rng_, avoid)];
}

std::string SentenceGenerator::render(std::size_t frameIndex, bool fromBags) {
    const Frame &frame = frames_[frameIndex];
    std::string sentence;
    std::map<std::string, std::size_t> lastPick;  // per fresh list, so a random pick never repeats the one before it
    for (std::size_t t = 0; t < frame.tokens.size(); ++t) {
        const Token &token = frame.tokens[t];
        switch (token.kind) {
            case Token::Kind::Text:
                sentence += token.text;
                break;
            case Token::Kind::Choice:
                sentence += token.options[fromBags ? choiceBags_[frameIndex * 64 + t].draw(token.options.size(), rng_)
                                                   : rng_() % token.options.size()];
                break;
            case Token::Kind::Number:
                sentence += std::to_string(token.low +
                                           static_cast<int>(rng_() % static_cast<unsigned>(token.high - token.low + 1)));
                break;
            case Token::Kind::Stable: {
                auto pick = passagePicks_.find(token.text);
                if (pick == passagePicks_.end()) {
                    const std::vector<std::string> &words = lists_.at(token.text);
                    pick = passagePicks_.emplace(token.text, words[listBags_['@' + token.text].draw(words.size(), rng_)])
                               .first;
                }
                sentence += pick->second;
                break;
            }
            case Token::Kind::Fresh: {
                const std::vector<std::string> &words = lists_.at(token.text);
                std::size_t pick = fromBags ? listBags_['*' + token.text].draw(words.size(), rng_) : rng_() % words.size();
                const auto before = lastPick.find(token.text);
                if (!fromBags && before != lastPick.end() && before->second == pick && words.size() > 1) {
                    pick = (pick + 1 + rng_() % (words.size() - 1)) % words.size();
                }
                lastPick[token.text] = pick;
                sentence += words[pick];
                break;
            }
        }
    }
    return sentence;
}

std::string SentenceGenerator::writeSentence(std::size_t frame, const std::vector<std::string> &passageSoFar) {
    const auto isNew = [&](const std::string &sentence) {
        return !sentencesGiven_.count(sentence) &&
               std::find(passageSoFar.begin(), passageSoFar.end(), sentence) == passageSoFar.end();
    };
    // The bags' choice first. A repeat is written again with choices drawn at random: drawing again from the bags would
    // walk them in step and could land on the same choices every time. If nothing new turns up, the bags' choice stays.
    const std::string first = render(frame, true);
    if (isNew(first)) {
        return first;
    }
    for (int attempt = 1; attempt < kSentenceTries; ++attempt) {
        std::string sentence = render(frame, false);
        if (isNew(sentence)) {
            return sentence;
        }
    }
    return first;
}

GeneratedPassage SentenceGenerator::next(const std::string &requestedTopic,
                                         std::optional<PracticeDifficulty> requestedDifficulty) {
    GeneratedPassage passage;
    if (frames_.empty()) {
        return passage;
    }
    const bool known = std::find(topics_.begin(), topics_.end(), requestedTopic) != topics_.end();
    const std::string topic = known ? requestedTopic : topics_[topicBag_.draw(topics_.size(), rng_)];
    const PracticeDifficulty difficulty =
        requestedDifficulty ? *requestedDifficulty : kDifficulties[difficultyBag_.draw(3, rng_)];
    const Length length = lengthFor(difficulty);
    const std::vector<int> levels = levelsFor(difficulty);

    std::string text;
    std::vector<std::string> sentences;
    for (int attempt = 0; attempt < kPassageTries; ++attempt) {
        passagePicks_.clear();
        sentences.clear();
        text.clear();
        std::set<std::size_t> used;
        int skips = 0;
        while (text.size() < length.fewest && skips < kOverlongSkips) {
            // The opening sentence is of the passage's own level, so every passage shows its difficulty.
            const std::size_t frame = drawFrame(topic, sentences.empty() ? std::vector<int>{levels.back()} : levels, used);
            std::string sentence = writeSentence(frame, sentences);
            const std::size_t grown = text.size() + (text.empty() ? 0 : 1) + sentence.size();
            if (grown > length.most && !sentences.empty()) {
                ++skips;
                continue;
            }
            used.insert(frame);
            text += (text.empty() ? "" : " ") + sentence;
            sentences.push_back(std::move(sentence));
        }
        if (!passagesGiven_.count(text)) {
            break;
        }
    }
    passagesGiven_.insert(text);
    sentencesGiven_.insert(sentences.begin(), sentences.end());
    passage.prompt.id = "sentences-" + std::to_string(++passagesWritten_);
    passage.prompt.category = topic;
    passage.prompt.difficulty = difficulty;
    passage.prompt.text = std::move(text);
    passage.sentences = std::move(sentences);
    return passage;
}

}  // namespace typing::application
