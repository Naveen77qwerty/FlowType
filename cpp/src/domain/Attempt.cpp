#include "domain/Attempt.h"

#include <algorithm>
#include <map>
#include <stdexcept>

namespace typing::domain {

namespace {

std::u32string decodeUtf8(std::string_view utf8) {
    std::u32string out;
    out.reserve(utf8.size());

    std::size_t i = 0;
    while (i < utf8.size()) {
        const auto byte0 = static_cast<unsigned char>(utf8[i]);
        char32_t cp = 0;
        std::size_t extra = 0;

        if ((byte0 & 0x80U) == 0) {
            cp = byte0;
            extra = 0;
        } else if ((byte0 & 0xE0U) == 0xC0U) {
            cp = byte0 & 0x1FU;
            extra = 1;
        } else if ((byte0 & 0xF0U) == 0xE0U) {
            cp = byte0 & 0x0FU;
            extra = 2;
        } else if ((byte0 & 0xF8U) == 0xF0U) {
            cp = byte0 & 0x07U;
            extra = 3;
        } else {
            // Replace malformed leading byte with U+FFFD replacement character.
            out.push_back(U'\uFFFD');
            ++i;
            continue;
        }

        if (i + extra >= utf8.size()) {
            out.push_back(U'\uFFFD');
            break;
        }

        bool valid = true;
        for (std::size_t j = 1; j <= extra; ++j) {
            const auto cont = static_cast<unsigned char>(utf8[i + j]);
            if ((cont & 0xC0U) != 0x80U) {
                valid = false;
                break;
            }
            cp = (cp << 6U) | (cont & 0x3FU);
        }

        if (!valid) {
            out.push_back(U'\uFFFD');
            ++i;
            continue;
        }

        out.push_back(cp);
        i += 1 + extra;
    }

    return out;
}

std::string encodeUtf8(const std::u32string& codePoints) {
    std::string out;
    out.reserve(codePoints.size());

    for (char32_t cp : codePoints) {
        if (cp <= 0x7FU) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FFU) {
            out.push_back(static_cast<char>(0xC0U | ((cp >> 6U) & 0x1FU)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        } else if (cp <= 0xFFFFU) {
            out.push_back(static_cast<char>(0xE0U | ((cp >> 12U) & 0x0FU)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        } else {
            out.push_back(static_cast<char>(0xF0U | ((cp >> 18U) & 0x07U)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        }
    }

    return out;
}

std::string keyName(char32_t codePoint) {
    if (codePoint == U' ') {
        return "space";
    }
    std::string key = encodeUtf8(std::u32string(1, codePoint));
    if (key.size() == 1 && key.front() >= 'A' && key.front() <= 'Z') {
        key.front() = static_cast<char>(key.front() - 'A' + 'a');
    }
    return key;
}

/// Letters of any script: ASCII letters and everything from Latin-1's letters up, except its two maths signs.
bool isLetter(char32_t codePoint) {
    return (codePoint >= U'a' && codePoint <= U'z') || (codePoint >= U'A' && codePoint <= U'Z') ||
           (codePoint >= 0xC0 && codePoint != 0xD7 && codePoint != 0xF7);
}

/// A run of letters as a target name: lower case (ASCII and Latin-1), UTF-8.
std::string letterRun(std::u32string run) {
    for (char32_t &codePoint : run) {
        if ((codePoint >= U'A' && codePoint <= U'Z') || (codePoint >= 0xC0 && codePoint <= 0xDE && codePoint != 0xD7)) {
            codePoint += 0x20;
        }
    }
    return encodeUtf8(run);
}

}  // namespace

Attempt::Attempt(std::string_view utf8Prompt)
    : prompt_(decodeUtf8(utf8Prompt)),
      substitutionsByPosition_(prompt_.size(), 0),
      correctedByPosition_(prompt_.size(), 0),
      typedSubstitutionsByPosition_(prompt_.size()),
      firstTryByPosition_(prompt_.size(), 0),
      latencyMsByPosition_(prompt_.size(), -1.0) {
    if (prompt_.empty()) {
        throw std::invalid_argument("Attempt prompt cannot be empty");
    }
}

bool Attempt::start(TimePoint now) {
    if (state_ != AttemptState::NotStarted) {
        return false;
    }
    state_ = AttemptState::InProgress;
    startTime_ = now;
    return true;
}

bool Attempt::pause(TimePoint now) {
    if (state_ != AttemptState::InProgress) {
        return false;
    }
    state_ = AttemptState::Paused;
    pauseStartTime_ = now;
    lastKeystrokeTime_.reset();  // the time away says nothing about the next key
    return true;
}

bool Attempt::resume(TimePoint now) {
    if (state_ != AttemptState::Paused || !pauseStartTime_.has_value()) {
        return false;
    }
    if (now > *pauseStartTime_) {
        pausedDuration_ += now - *pauseStartTime_;
    }
    pauseStartTime_.reset();
    state_ = AttemptState::InProgress;
    return true;
}

bool Attempt::applyInput(char32_t codePoint, TimePoint now) {
    if (state_ == AttemptState::Completed || state_ == AttemptState::Paused) {
        return false;
    }
    if (input_.size() >= prompt_.size()) {
        return false;
    }

    if (state_ == AttemptState::NotStarted) {
        start(now);
    }

    const std::size_t index = input_.size();
    const bool correct = codePoint == prompt_[index];
    if (firstTryByPosition_[index] == 0) {
        firstTryByPosition_[index] = correct ? 1 : -1;
        if (correct && lastKeystrokeTime_.has_value() && now >= *lastKeystrokeTime_) {
            const double pauseMs = std::chrono::duration<double, std::milli>(now - *lastKeystrokeTime_).count();
            if (pauseMs <= kMaxTimedPauseMs) {
                latencyMsByPosition_[index] = pauseMs;
            }
        }
    }
    lastKeystrokeTime_ = now;
    if (!correct) {
        ++errorEvents_;
        ++substitutionsByPosition_[index];
        const std::string typedKey = keyName(codePoint);
        auto& typedKeys = typedSubstitutionsByPosition_[index];
        auto typed = std::find_if(typedKeys.begin(), typedKeys.end(), [&](const auto& item) {
            return item.typedKey == typedKey;
        });
        if (typed == typedKeys.end()) {
            typedKeys.push_back({typedKey, 1, 0});
        } else {
            ++typed->substitutions;
        }
    }
    input_.push_back(codePoint);

    if (input_.size() == prompt_.size()) {
        finish(now);
    }
    return true;
}

std::size_t Attempt::applyUtf8Input(std::string_view utf8Text, TimePoint now) {
    const std::u32string codePoints = decodeUtf8(utf8Text);
    std::size_t accepted = 0;
    for (char32_t cp : codePoints) {
        if (!applyInput(cp, now)) {
            break;
        }
        ++accepted;
    }
    return accepted;
}

bool Attempt::backspace(TimePoint now) {
    if (state_ != AttemptState::InProgress || input_.empty()) {
        return false;
    }
    lastKeystrokeTime_ = now;
    const std::size_t index = input_.size() - 1;
    if (input_[index] != prompt_[index]) {
        ++correctedByPosition_[index];
        const std::string typedKey = keyName(input_[index]);
        auto& typedKeys = typedSubstitutionsByPosition_[index];
        const auto typed = std::find_if(typedKeys.begin(), typedKeys.end(), [&](const auto& item) {
            return item.typedKey == typedKey;
        });
        if (typed != typedKeys.end()) {
            ++typed->correctedMistakes;
        }
    }
    input_.pop_back();
    ++backspaceCount_;
    return true;
}

bool Attempt::finish(TimePoint now) {
    if (state_ == AttemptState::Completed) {
        return false;
    }
    if (state_ == AttemptState::NotStarted) {
        startTime_ = now;
    }
    if (state_ == AttemptState::Paused && pauseStartTime_.has_value()) {
        now = *pauseStartTime_;
    }
    state_ = AttemptState::Completed;
    endTime_ = (startTime_.has_value() && now < *startTime_) ? *startTime_ : now;
    return true;
}

std::string Attempt::promptUtf8() const {
    return encodeUtf8(prompt_);
}

std::string Attempt::typedUtf8() const {
    return encodeUtf8(input_);
}

std::vector<KeyErrorSummary> Attempt::keyErrorSummaries() const {
    std::map<std::string, KeyErrorSummary> summaries;
    for (std::size_t i = 0; i < prompt_.size(); ++i) {
        const std::string key = keyName(prompt_[i]);

        auto [it, inserted] = summaries.try_emplace(key);
        KeyErrorSummary& summary = it->second;
        if (inserted) {
            summary.expectedKey = key;
        }
        ++summary.exposures;
        summary.substitutions += substitutionsByPosition_[i];
        summary.correctedMistakes += correctedByPosition_[i];
        for (const TypedKeyErrorSummary& typed : typedSubstitutionsByPosition_[i]) {
            auto existing = std::find_if(
                summary.typedKeySubstitutions.begin(), summary.typedKeySubstitutions.end(),
                [&](const auto& item) { return item.typedKey == typed.typedKey; });
            if (existing == summary.typedKeySubstitutions.end()) {
                summary.typedKeySubstitutions.push_back(typed);
            } else {
                existing->substitutions += typed.substitutions;
                existing->correctedMistakes += typed.correctedMistakes;
            }
        }
        if (i >= input_.size()) {
            ++summary.misses;
        }
    }

    std::vector<KeyErrorSummary> result;
    result.reserve(summaries.size());
    for (auto& [key, summary] : summaries) {
        (void)key;
        result.push_back(std::move(summary));
    }
    return result;
}

AttemptObservations Attempt::observations() const {
    std::map<std::string, TargetObservation> keys;
    std::map<std::string, TargetObservation> bigrams;
    std::map<std::string, TargetObservation> trigrams;
    std::vector<double> latencies;
    const auto record = [this](std::map<std::string, TargetObservation> &targets, const std::string &name,
                               std::size_t index) {
        TargetObservation &target = targets[name];
        target.target = name;
        ++target.exposures;
        if (firstTryByPosition_[index] < 0) {
            ++target.errors;
            if (input_[index] == prompt_[index]) {
                ++target.corrected;
            }
        } else if (latencyMsByPosition_[index] >= 0.0) {
            ++target.timed;
            target.totalLatencyMs += latencyMsByPosition_[index];
        }
    };
    for (std::size_t i = 0; i < input_.size(); ++i) {
        record(keys, keyName(prompt_[i]), i);
        if (latencyMsByPosition_[i] >= 0.0) {
            latencies.push_back(latencyMsByPosition_[i]);
        }
        const auto cleanLetter = [this](std::size_t at) {
            return isLetter(prompt_[at]) && firstTryByPosition_[at] > 0;
        };
        if (!isLetter(prompt_[i])) {
            continue;
        }
        if (i >= 1 && cleanLetter(i - 1)) {
            record(bigrams, letterRun(prompt_.substr(i - 1, 2)), i);
            if (i >= 2 && cleanLetter(i - 2)) {
                record(trigrams, letterRun(prompt_.substr(i - 2, 3)), i);
            }
        }
    }

    AttemptObservations result;
    const auto flatten = [](std::map<std::string, TargetObservation> &targets) {
        std::vector<TargetObservation> list;
        list.reserve(targets.size());
        for (auto &[name, target] : targets) {
            (void)name;
            list.push_back(std::move(target));
        }
        return list;
    };
    result.keys = flatten(keys);
    result.bigrams = flatten(bigrams);
    result.trigrams = flatten(trigrams);
    if (!latencies.empty()) {
        const auto middle = latencies.begin() + static_cast<std::ptrdiff_t>(latencies.size() / 2);
        std::nth_element(latencies.begin(), middle, latencies.end());
        result.medianLatencyMs = *middle;
        if (latencies.size() % 2 == 0) {
            result.medianLatencyMs = (result.medianLatencyMs + *std::max_element(latencies.begin(), middle)) / 2.0;
        }
    }
    return result;
}

std::vector<CharacterStatus> Attempt::statuses() const {
    std::vector<CharacterStatus> result(prompt_.size(), CharacterStatus::Pending);

    for (std::size_t i = 0; i < input_.size(); ++i) {
        result[i] = (input_[i] == prompt_[i])
                        ? CharacterStatus::Correct
                        : CharacterStatus::Incorrect;
    }

    if (state_ != AttemptState::Completed && input_.size() < prompt_.size()) {
        result[input_.size()] = CharacterStatus::Current;
    }

    return result;
}

std::size_t Attempt::correctCharacters() const noexcept {
    std::size_t count = 0;
    for (std::size_t i = 0; i < input_.size(); ++i) {
        if (input_[i] == prompt_[i]) {
            ++count;
        }
    }
    return count;
}

std::size_t Attempt::incorrectCharacters() const noexcept {
    return input_.size() - correctCharacters();
}

double Attempt::elapsedSeconds(TimePoint now) const noexcept {
    if (!startTime_.has_value()) {
        return 0.0;
    }
    const TimePoint effectiveEnd = endTime_.has_value()
                                       ? *endTime_
                                       : (state_ == AttemptState::Paused && pauseStartTime_.has_value()
                                              ? *pauseStartTime_
                                              : now);
    if (effectiveEnd <= *startTime_) {
        return 0.0;
    }
    const Clock::duration activeDuration = effectiveEnd - *startTime_ - pausedDuration_;
    if (activeDuration <= Clock::duration::zero()) {
        return 0.0;
    }
    return std::chrono::duration<double>(activeDuration).count();
}

}  // namespace typing::domain
