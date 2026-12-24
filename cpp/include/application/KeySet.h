#pragma once

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace typing::application {

/// The keys a learner may be asked to type: the curriculum's limit on personalized practice.
///
/// Keys are named the way saved observations name them: the lower-case character itself, or "space". Lesson key ids
/// ("comma", "enter", "shift") are accepted and translated. A default KeySet has no limit.
class KeySet {
public:
    KeySet() = default;

    /// The keys named, by lesson id or by character. An empty list still means no keys, not every key.
    [[nodiscard]] static KeySet fromKeys(const std::vector<std::string> &keys);

    [[nodiscard]] bool unrestricted() const noexcept { return unrestricted_; }

    /// Whether `key`, named as observations name keys ("a", "space", ","), may be typed.
    [[nodiscard]] bool allowsKey(std::string_view key) const;

    /// Whether every character of `text` can be typed with these keys. A capital or a shifted symbol needs shift.
    [[nodiscard]] bool allowsText(std::string_view text) const;

    /// The keys, named as observations name them (no "shift"); empty when unrestricted.
    [[nodiscard]] std::vector<std::string> keys() const { return {keys_.begin(), keys_.end()}; }

private:
    bool unrestricted_ = true;
    bool shift_ = false;
    std::set<std::string> keys_;
};

}  // namespace typing::application
