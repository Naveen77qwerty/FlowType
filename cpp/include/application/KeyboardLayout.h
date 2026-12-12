#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace typing::application {

enum class Hand { Left, Right, Either };
enum class Finger { Pinky, Ring, Middle, Index, Thumb };

struct KeyInfo {
    char32_t base = 0;
    char32_t shifted = 0;
    Hand hand = Hand::Either;
    Finger finger = Finger::Index;
    int row = 0;
    std::string id;
    std::string label;
};

class KeyboardLayout final {
public:
    [[nodiscard]] static const KeyboardLayout& usQwerty();
    /// Every layout the app knows, US first.
    [[nodiscard]] static const std::vector<const KeyboardLayout*>& all();
    /// The layouts the app offers: those whose lessons are ready (see lessonsReady()), US first.
    [[nodiscard]] static const std::vector<const KeyboardLayout*>& offered();
    /// The layout with this id; an unknown id gives US.
    [[nodiscard]] static const KeyboardLayout& byId(std::string_view id);
    /// The layout the app is drawing and teaching right now: US until another is chosen.
    [[nodiscard]] static const KeyboardLayout& current();
    static void setCurrent(const KeyboardLayout& layout);

    [[nodiscard]] const std::string& id() const noexcept { return id_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    /// Whether the board has an AltGr key in place of the right Alt.
    [[nodiscard]] bool hasAltGr() const noexcept { return altGr_; }
    /// Whether the lessons are ready for this layout. The board and key data of every layout are complete, but the
    /// app offers only the layouts whose lessons read correctly (the rest wait for regenerated drills or overrides).
    [[nodiscard]] bool lessonsReady() const noexcept { return lessonsReady_; }
    [[nodiscard]] const std::vector<KeyInfo>& keys() const noexcept { return keys_; }
    [[nodiscard]] const KeyInfo* find(char32_t typed) const noexcept;
    /// The key at the position with this id ("j", "semicolon", "space" ...), or null when the layout has none.
    [[nodiscard]] const KeyInfo* findById(std::string_view id) const noexcept;
    [[nodiscard]] bool needsShift(char32_t typed) const noexcept;
    [[nodiscard]] std::string keyId(char32_t typed) const;
    [[nodiscard]] std::string fingerLabel(char32_t typed) const;

private:
    KeyboardLayout(std::string id, std::string name, std::vector<KeyInfo> keys, bool altGr = false,
                   bool lessonsReady = true);
    std::string id_;
    std::string name_;
    bool altGr_ = false;
    bool lessonsReady_ = true;
    std::vector<KeyInfo> keys_;
};

}  // namespace typing::application
