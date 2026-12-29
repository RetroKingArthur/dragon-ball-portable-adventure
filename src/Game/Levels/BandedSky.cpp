#include "Game/Levels/BandedSky.hpp"

#include <cstdint>

namespace game {

void BandedSky::step(Level& level, engine::Display& display, Lines how) {
    struct Band {
        int speed;
        int end;  // the line of the map behind it
    };
    constexpr std::array<Band, 6> bands{{{64, 47}, {48, 95}, {32, 127}, {16, 206}, {32, 225}, {48, 0x7fffffff}}};
    constexpr int repeats = 0x1000;
    for (std::size_t i = 0; i < bands.size(); ++i) places_[i] = (places_[i] + bands[i].speed) % repeats;

    std::array<std::uint16_t, engine::Display::lines> lines{};
    std::size_t band = 0;
    int line = level.camera().y();
    for (std::uint16_t& place : lines) {
        while (line >= bands[band].end) ++band;
        place = static_cast<std::uint16_t>(places_[band] / 16);
        ++line;
    }
    if (how == Lines::shown)
        display.scroll_x_by_line(static_cast<int>(Layer::back), lines);
    else
        display.fill_lines(engine::Display::LinesOf::next_picture, lines);
    level.scroll(Layer::back).y = level.camera().y();
}

}  // namespace game
