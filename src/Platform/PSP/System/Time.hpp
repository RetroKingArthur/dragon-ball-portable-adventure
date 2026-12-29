#pragma once
// The game goes with the screen of the PSP.
#include "Engine/Interfaces/Time.hpp"

#include <cstdint>

namespace platforms::psp {

// The step goes with the screen: 59.94 a second instead of 59.73. Nobody hears or sees that; both kept apart would stutter every five seconds.
class ScreenClock final : public engine::Clock {
public:
    void wait_for_step(double steps_per_second) override;
    bool is_late() const override;
    std::uint64_t microseconds() const override;

private:
    unsigned due_ = 0;  // in pictures of the screen
};

}  // namespace platforms::psp
