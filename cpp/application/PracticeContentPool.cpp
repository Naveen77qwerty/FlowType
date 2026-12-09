#include "application/PracticeContentPool.h"

#include <algorithm>
#include <set>
#include <utility>

namespace typing::application {

namespace {

std::uint64_t makeRandomSeed() {
    std::random_device rd;
    return (static_cast<std::uint64_t>(rd()) << 32U) ^ static_cast<std::uint64_t>(rd());
}

}  // namespace

PracticeContentPool::PracticeContentPool(std::vector<domain::PracticePrompt> prompts)
    : PracticeContentPool(std::move(prompts), makeRandomSeed()) {}

PracticeContentPool::PracticeContentPool(
    std::vector<domain::PracticePrompt> prompts,
    std::uint64_t seed)
    : prompts_(std::move(prompts)), rng_(seed) {}

std::vector<std::string> PracticeContentPool::categories() const {
    std::set<std::string> unique;
    for (const auto& prompt : prompts_) {
        if (!prompt.category.empty()) {
            unique.insert(prompt.category);
        }
    }
    return {unique.begin(), unique.end()};
}

std::optional<domain::PracticePrompt> PracticeContentPool::nextPrompt(
    const PracticeFilter& filter) {
    const std::vector<std::size_t> matching = matchingIndices(filter);
    if (matching.empty()) {
        return std::nullopt;
    }

    PoolState& state = pools_[makeFilterKey(filter)];
    if (state.remainingIndices.empty()) {
        state.remainingIndices = matching;
        std::shuffle(state.remainingIndices.begin(), state.remainingIndices.end(), rng_);

        if (state.remainingIndices.size() > 1 && state.lastServedId.has_value() &&
            prompts_[state.remainingIndices.back()].id == *state.lastServedId) {
            std::swap(state.remainingIndices.back(), state.remainingIndices.front());
        }
    }

    const std::size_t chosenIndex = state.remainingIndices.back();
    state.remainingIndices.pop_back();
    state.lastServedId = prompts_[chosenIndex].id;
    return prompts_[chosenIndex];
}

std::string PracticeContentPool::makeFilterKey(const PracticeFilter& filter) {
    std::string key;
    if (filter.category.has_value()) {
        key += *filter.category;
    } else {
        key += "*";
    }
    key += "|";
    if (filter.difficulty.has_value()) {
        key += std::to_string(static_cast<int>(*filter.difficulty));
    } else {
        key += "*";
    }
    return key;
}

std::vector<std::size_t> PracticeContentPool::matchingIndices(
    const PracticeFilter& filter) const {
    std::vector<std::size_t> indices;
    indices.reserve(prompts_.size());

    for (std::size_t i = 0; i < prompts_.size(); ++i) {
        const auto& prompt = prompts_[i];
        if (filter.category.has_value() && prompt.category != *filter.category) {
            continue;
        }
        if (filter.difficulty.has_value() && prompt.difficulty != *filter.difficulty) {
            continue;
        }
        indices.push_back(i);
    }
    return indices;
}

}  // namespace typing::application
