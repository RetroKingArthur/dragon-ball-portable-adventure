#pragma once
// What a player can do, whatever is pressed for it. Menus and texts know only `confirm` and `back`, which always have the same buttons;
// on the original these are those of `jump` and `attack`.
#include <cstdint>

namespace engine {

enum class Action : std::uint8_t { jump, attack, menu, pause, right, left, up, down, charge, guard, confirm, back, count };

class Actions {
public:
    // All but `confirm` and `back`
    static constexpr std::uint16_t of_the_original = 0x3ff;

    // One bit for each, in the order of the list above
    static constexpr Actions of(std::uint16_t bits) {
        Actions actions;
        actions.held_ = bits;
        return actions;
    }
    void set(Action action, bool on = true) {
        const auto bit = static_cast<std::uint16_t>(1u << static_cast<unsigned>(action));
        held_ = static_cast<std::uint16_t>(on ? held_ | bit : held_ & ~bit);
    }
    bool has(Action action) const { return (held_ >> static_cast<unsigned>(action) & 1) != 0; }
    // One bit for each action, in the order of the list above.
    // `confirm` and `back` like `jump` and `attack`, for buttons that nobody has pressed: in a recording or in a scene
    static constexpr std::uint16_t with_those_of_menus(std::uint16_t bits) {
        const auto original = static_cast<std::uint16_t>(bits & of_the_original);
        return static_cast<std::uint16_t>(original | (original & 3) << static_cast<unsigned>(Action::confirm));
    }
    std::uint16_t bits() const { return held_; }

private:
    std::uint16_t held_ = 0;
};

// The buttons in one step
struct Input {
    Actions held;
    Actions pressed;   // just now
    Actions repeated;  // the same, and again and again while a button stays down
    Actions released;  // just now
};

}  // namespace engine
