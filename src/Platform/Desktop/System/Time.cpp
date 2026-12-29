#include "Platform/Desktop/System/Time.hpp"

#include <SDL3/SDL.h>

namespace platforms::desktop {

void SystemClock::wait_for_step(double steps_per_second) {
    const auto length = static_cast<std::uint64_t>(1e9 / steps_per_second);
    const std::uint64_t now = SDL_GetTicksNS();
    if (next_ == 0 || now > next_ + 10 * length) next_ = now;
    if (now < next_) SDL_DelayPrecise(next_ - now);
    next_ += length;
}

std::uint64_t SystemClock::microseconds() const { return SDL_GetTicksNS() / 1000; }

}  // namespace platforms::desktop
