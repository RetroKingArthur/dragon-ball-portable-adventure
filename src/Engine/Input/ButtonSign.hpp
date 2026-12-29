#pragma once
// What is written on a button, for the pictures of it in menus and texts.
#include <string>

namespace engine {

struct ButtonSign {
    enum class Kind { round, shoulder, key, cross, circle, square, triangle };

    Kind kind = Kind::round;
    std::string text;  // capitals, digits, + and -; up to three. The shapes have none
    bool operator==(const ButtonSign&) const = default;
};

}  // namespace engine
