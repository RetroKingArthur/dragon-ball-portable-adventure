#include "Engine/Input/Buttons.hpp"

namespace engine {

void Buttons::step(Bits held) {
    pressed_ = static_cast<Bits>(held & ~held_);
    released_ = static_cast<Bits>(held_ & ~held);
    held_ = held;
    repeated_ = pressed_;
    for (unsigned button = 0; button < count; ++button) {
        const auto bit = static_cast<Bits>(1u << button);
        int& wait = wait_[button];
        if ((held & bit) == 0) {
            wait = first_wait;
        } else if (wait != 0) {
            --wait;
        } else {
            repeated_ |= bit;
            wait = next_wait;
        }
    }
}

}  // namespace engine
