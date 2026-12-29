#include "Game/Levels/LevelLayer.hpp"

#include <array>

namespace game {

void LevelLayer::start(int x, int y) {
    move(x, y);
    started_ = true;
    painter_ = nullptr;
}

void LevelLayer::move(int x, int y) {
    constexpr int cell = 8;  // pixels
    place_ = {x / cell, y / cell};
}

void LevelLayer::draw(engine::Display& display, const PictureMap& map) const {
    if (painter_) return painter_();
    constexpr int side = 32;  // of the background, in cells
    // A map of blocks is only there when the layer has been started, one big picture always
    const bool visible = started_ || map.is_one_picture();
    for (int y = 0; y < side; ++y) {
        std::array<std::uint16_t, side> cells{};
        if (visible)
            for (int x = 0; x < side; ++x) cells[static_cast<std::size_t>(x)] = map.cell(place_.column + x, place_.row + y);
        display.show_cells_in(map_of(layer_), y, cells);
    }
}

}  // namespace game
