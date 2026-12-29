#include "Game/WorldMap/ColourPulse.hpp"

#include <algorithm>

namespace game {

ColourPulse::ColourPulse(engine::Palettes& palettes, std::span<const engine::Colour> colours) : palettes_(palettes) {
    std::ranges::copy(colours.subspan(first, count), normal_.begin());
    now_ = normal_;
}

void ColourPulse::step() {
    constexpr int steps_for_a_change = 6;
    constexpr int changes_in_a_row = 7;
    constexpr int parts = 3;  // red, green and blue
    constexpr int bits = 5;
    constexpr int brightest = 31;
    if (++steps_ < steps_for_a_change) return;
    steps_ = 0;
    for (std::size_t i = 0; i < count; ++i) {
        int colour = 0;
        for (int part = 0; part < parts; ++part) {
            const int value = now_[i] >> part * bits & brightest;
            const int least = normal_[i] >> part * bits & brightest;
            colour |= (brighter_ ? std::min(value + 1, brightest) : std::max(value - 1, least)) << part * bits;
        }
        now_[i] = static_cast<engine::Colour>(colour);
    }
    palettes_.load_background(now_, first);
    if (++changes_ < changes_in_a_row) return;
    changes_ = 0;
    brighter_ = !brighter_;
}

}  // namespace game
