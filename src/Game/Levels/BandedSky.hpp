#pragma once
// A sky whose clouds fly in six bands, those far up and far down the fastest. For a level in which nobody plays: its back is the sky.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Levels/Level.hpp"

#include <array>

namespace game {

class BandedSky {
public:
    // `kept`: the bands go on, but the picture does not show them
    enum class Lines : bool { shown, kept };
    void step(Level& level, engine::Display& display, Lines how = Lines::shown);

private:
    std::array<int, 6> places_{};  // in 1/16 of a pixel
};

}  // namespace game
