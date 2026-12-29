#pragma once
// Buttons from step to step: which are held, new, let go. A button that is held repeats itself after a while, for menus. One bit for each button.
#include <array>
#include <cstdint>

namespace engine {

class Buttons {
public:
    using Bits = std::uint16_t;

    void step(Bits held);

    Bits held() const { return held_; }
    Bits pressed() const { return pressed_; }
    Bits released() const { return released_; }
    Bits repeated() const { return repeated_; }  // new, or held for so long that it counts again

private:
    static constexpr int count = 12;
    static constexpr int first_wait = 20;
    static constexpr int next_wait = 8;

    Bits held_ = 0;
    Bits pressed_ = 0;
    Bits released_ = 0;
    Bits repeated_ = 0;
    std::array<int, count> wait_{};
};

}  // namespace engine
