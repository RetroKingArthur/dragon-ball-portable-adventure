#pragma once
// Parts of a background that change again and again: tiles that move, like water, and colours that glow.
#include "Engine/Renderer/Colours/Palettes.hpp"

#include <cstdint>
#include <vector>

namespace engine {

struct TileCycle {
    int first = 0;  // of the bytes of the tiles that it belongs to
    std::vector<int> steps;  // that each picture is seen
    std::vector<std::vector<std::uint8_t>> pictures;
};

struct ColourCycle {
    int first = 0;
    std::vector<int> steps;
    std::vector<std::vector<Colour>> colours;
};

// Which of them is seen now. Both begin with the second one at once; the original does so too.
class CycleClock {
public:
    // The number of the next one if it is its turn now, otherwise -1
    int step(const std::vector<int>& steps) {
        if (steps.empty()) return -1;
        if (time_ < steps[now_]) {
            ++time_;
            return -1;
        }
        time_ = 0;
        now_ = (now_ + 1) % steps.size();
        return static_cast<int>(now_);
    }

private:
    int time_ = 255;
    std::size_t now_ = 0;
};

}  // namespace engine
