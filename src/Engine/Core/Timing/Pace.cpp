#include "Engine/Core/Timing/Pace.hpp"

namespace engine {

Pace::Pace(System& system, int megahertz)
    : system_(system), usual_(megahertz != 0 ? megahertz : system.usual_clock()), now_(system.full_clock()) {}

void Pace::loads() {
    quiet_ = 0;
    system_.keep_awake(true);
    change(system_.full_clock());
}

void Pace::end_step(std::uint32_t worked, bool writes) {
    system_.keep_awake(writes);
    if (worked > long_step) {
        quiet_ = 0;
        change(system_.full_clock());
    }
    if (++quiet_ >= quiet_steps) change(usual_);
}

void Pace::change(int megahertz) {
    if (system_.full_clock() == 0 || megahertz == now_) return;
    system_.set_clock(megahertz);
    now_ = megahertz;
}

}  // namespace engine
