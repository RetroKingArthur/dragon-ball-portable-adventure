#pragma once
// The whole screen goes to black or white, or comes out of it, beside everything else that runs.
#include "Engine/Renderer/Display/Display.hpp"

#include <cstdint>

namespace engine {

struct ScreenFade {
    enum class Way : std::uint8_t { to_black = 1, from_black, to_white, from_white };
    enum Flag : std::uint8_t { white = 1, stays = 2, over = 0x10 };
    static constexpr int full = 0x1000;

    std::int16_t speed;
    std::int16_t level;  // in 1/256 of a sixteenth
    std::int16_t target;
    std::uint8_t flags;
    std::uint8_t layers;
    std::uint8_t wait;  // steps before it moves
    std::uint8_t unknown_9[3];

    void begin(Way way);
    void show(Display& display) const;
    // False when it is over
    bool step(Display& display);
    // Has the picture gone, and does it stay so?
    bool done() const { return (flags & stays) != 0 && has_arrived(); }

private:
    bool has_arrived() const { return speed < 0 ? level <= target : level >= target; }
};
static_assert(sizeof(ScreenFade) == 0xc);

}  // namespace engine
