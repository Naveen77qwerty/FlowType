#pragma once

#include "domain/PracticePrompt.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace typing::application {

/// One sentence pattern. In `text`:
///   {a|b|c}   one of the options;
///   {#3-12}   a whole number in that range;
///   {@list}   a pick from a word list that stays the same for the whole passage (a name, a town);
///   {*list}   a fresh pick from a word list each time (a weekday, a time of day).
/// Options cannot hold braces. `level` is 1 (plain), 2 (longer, with commas) or 3 (numbers and punctuation).
struct SentenceFrame {
    std::string topic;
    int level = 1;
    std::string text;
};

using WordLists = std::map<std::string, std::vector<std::string>>;

/// About a hundred hand-written frames over seven topics, written so every combination reads as a real sentence.
[[nodiscard]] const std::vector<SentenceFrame> &builtInSentenceFrames();
[[nodiscard]] const WordLists &builtInWordLists();

struct GeneratedPassage {
    domain::PracticePrompt prompt;
    std::vector<std::string> sentences;
};

/// Writes endless practice passages from sentence frames, so practice text is new every time.
///
/// Variety is kept by shuffle-bags: every frame of a topic and level is used once before any is used again, and every
/// option of a choice likewise, so a run of passages walks through the whole bank. A sentence already given this
/// session is written again with other choices, and a passage is never given twice. A difficulty sets the length and
/// the level of the frames: easy passages use plain frames only, and harder ones open with a frame of their own level.
class SentenceGenerator {
public:
    struct Length {
        std::size_t fewest;
        std::size_t most;
    };
    [[nodiscard]] static Length lengthFor(domain::PracticeDifficulty difficulty);

    SentenceGenerator();
    /// Throws std::invalid_argument when a frame is malformed or names a list that does not exist.
    explicit SentenceGenerator(std::uint32_t seed, std::vector<SentenceFrame> frames = builtInSentenceFrames(),
                               WordLists lists = builtInWordLists());

    /// The topics, in the order the frames first name them.
    [[nodiscard]] const std::vector<std::string> &topics() const noexcept { return topics_; }

    /// A new passage on `topic` (empty or unknown: each passage takes the next topic in turn) at `difficulty` (none:
    /// each passage takes the next difficulty in turn).
    [[nodiscard]] GeneratedPassage next(const std::string &topic, std::optional<domain::PracticeDifficulty> difficulty);

private:
    struct Token {
        enum class Kind { Text, Choice, Number, Stable, Fresh } kind = Kind::Text;
        std::string text;  ///< the literal, or the list name
        std::vector<std::string> options;
        int low = 0;
        int high = 0;
    };
    struct Frame {
        std::string topic;
        int level = 1;
        std::vector<Token> tokens;
    };
    /// Hands out 0..n-1 in a shuffled order, all before any again, and never the same one twice in a row.
    class Bag {
    public:
        std::size_t draw(std::size_t count, std::mt19937 &rng, const std::set<std::size_t> &avoid = {});

    private:
        std::vector<std::size_t> remaining_;
        std::optional<std::size_t> last_;
    };

    [[nodiscard]] std::size_t drawFrame(const std::string &topic, const std::vector<int> &levels,
                                        const std::set<std::size_t> &usedInPassage);
    /// One sentence from a frame; choices come from the shuffle-bags, or else at random.
    [[nodiscard]] std::string render(std::size_t frame, bool fromBags);
    [[nodiscard]] std::string writeSentence(std::size_t frame, const std::vector<std::string> &passageSoFar);

    std::mt19937 rng_;
    std::vector<Frame> frames_;
    WordLists lists_;
    std::vector<std::string> topics_;
    std::map<std::string, Bag> frameBags_;
    std::unordered_map<std::size_t, Bag> choiceBags_;
    std::map<std::string, Bag> listBags_;
    std::map<std::string, std::string> passagePicks_;
    Bag topicBag_;
    Bag difficultyBag_;
    std::set<std::string> sentencesGiven_;
    std::set<std::string> passagesGiven_;
    std::size_t passagesWritten_ = 0;
};

}  // namespace typing::application
