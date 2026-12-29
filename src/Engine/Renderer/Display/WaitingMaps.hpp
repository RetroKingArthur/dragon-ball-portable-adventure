#pragma once
// Maps of backgrounds that wait for the end of the step.
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Display/ShownPicture.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace engine {

class WaitingMaps {
public:
    // `width` in cells
    void add(int background, std::uint32_t to, int width, std::span<const std::uint8_t> bytes) {
        maps_.push_back({background, to, static_cast<std::uint32_t>(width), {bytes.begin(), bytes.end()}});
    }
    void copy(const ScreenSetup& setup, ShownPicture& shown);
    void forget() {
        maps_.clear();
    }

private:
    struct Map {
        int background = 0;
        std::uint32_t to = 0;
        std::uint32_t width = 0;
        std::vector<std::uint8_t> bytes;
    };
    std::vector<Map> maps_;
};

}  // namespace engine
