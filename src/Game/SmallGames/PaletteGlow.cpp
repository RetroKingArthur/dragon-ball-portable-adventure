#include "Game/SmallGames/PaletteGlow.hpp"

namespace game {

bool PaletteGlow::step(const Input&) {
    const auto over = [&](int length, State next) {
        if (++time_ < length) return false;
        time_ = 0;
        state_ = next;
        return true;
    };
    switch (state_) {
    case State::start:
        go_to(setting_.bright);
        state_ = State::there;
        break;
    case State::there:
        move();
        over(setting_.change, State::hold);
        break;
    case State::hold:
        if (over(setting_.hold, State::back)) go_to(setting_.normal);
        break;
    case State::back:
        move();
        over(setting_.change, State::rest);
        break;
    case State::rest:
        if (over(setting_.rest, State::there)) go_to(setting_.bright);
        break;
    }
    return true;
}

void PaletteGlow::go_to(int palette) {
    constexpr int bits = 5;
    constexpr int brightest = 31;
    constexpr int quarters = 4;
    for (std::size_t i = 0; i < colours; ++i) {
        const engine::Colour from = palettes_.sprite_colour(setting_.palette * static_cast<int>(colours) + static_cast<int>(i));
        const engine::Colour to = palettes_.sprite_colour(palette * static_cast<int>(colours) + static_cast<int>(i));
        for (std::size_t part = 0; part < 3; ++part) {
            const int now = from >> part * bits & brightest;
            ways_[i].now[part] = now * quarters;
            ways_[i].by[part] = ((to >> part * bits & brightest) - now) * quarters / setting_.change;
        }
    }
}

void PaletteGlow::move() {
    std::array<engine::Colour, colours> shown{};
    for (std::size_t i = 0; i < colours; ++i)
        for (std::size_t part = 0; part < 3; ++part) {
            ways_[i].now[part] += ways_[i].by[part];
            shown[i] = static_cast<engine::Colour>(shown[i] | (ways_[i].now[part] >> 2 & 31) << part * 5);
        }
    palettes_.load_sprites(shown, setting_.palette * static_cast<int>(colours));
}

void DarkerLevel::begin() {
    constexpr int behind = 0b01100;  // the level and the sky
    constexpr int sprites = 0b10000;
    display_.shade_and_mix_sprites(engine::Display::Shade::black, behind | sprites, 0, behind, {.front = 16, .behind = 0});
}

bool DarkerLevel::step(const Input&) {
    constexpr int length = 30;
    constexpr int dark = 5;
    level_ += dark * 256 / length;
    const bool arrived = ++time_ >= length;
    display_.set_fade(arrived ? dark : level_ >> 8);
    return !arrived;
}

}  // namespace game
