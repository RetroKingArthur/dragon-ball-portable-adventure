#pragma once
// A few colours of the map that get brighter and darker again, all the time.
#include "Engine/Renderer/Colours/Palettes.hpp"

#include <array>
#include <span>

namespace game {

class ColourPulse {
public:
    // `colours`: all of the background, as they are when it begins
    ColourPulse(engine::Palettes& palettes, std::span<const engine::Colour> colours);
    void step();

private:
    static constexpr std::size_t first = 209;
    static constexpr std::size_t count = 15;
    using Colours = std::array<engine::Colour, count>;

    engine::Palettes& palettes_;
    Colours normal_{};
    Colours now_{};
    bool brighter_ = true;
    int steps_ = 0;
    int changes_ = 0;
};

}  // namespace game
