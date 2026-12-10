#pragma once

#include <string>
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
    double xCenter = 0.0;
    double width = 1.0;
    std::string id;
    std::string label;
};

class KeyboardLayout final {
public:
    [[nodiscard]] static const KeyboardLayout& usQwerty();
    [[nodiscard]] const std::vector<KeyInfo>& keys() const noexcept { return keys_; }
    [[nodiscard]] const KeyInfo* find(char32_t typed) const noexcept;
    [[nodiscard]] bool needsShift(char32_t typed) const noexcept;
    [[nodiscard]] std::string keyId(char32_t typed) const;
    [[nodiscard]] std::string fingerLabel(char32_t typed) const;

private:
    KeyboardLayout();
    std::vector<KeyInfo> keys_;
};

}  // namespace typing::application
