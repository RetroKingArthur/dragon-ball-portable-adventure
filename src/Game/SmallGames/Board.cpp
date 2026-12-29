#include "Game/SmallGames/Board.hpp"

namespace game {

void Board::add(const std::string& name, bool keeps_colours) {
    auto& group = sprites_[name];
    const int number = static_cast<int>(group.size());
    const SpriteLook& look = layout_.sprite(name, number);
    const MenuPlace place = layout_.place(name, number);
    places_.push_back(tools_.sprite_room.take(look.tiles));
    group.push_back({.animation = look.animation, .x = static_cast<std::int16_t>(place.x), .y = static_cast<std::int16_t>(place.y), .order = look.order,
                     .kind = engine::Sprite::Kind::see_through, .place = places_.back(), .palette = look.palette, .keeps_colours = keeps_colours});
    tools_.animator.step(group.back());
}

void Board::animate(const std::string& name, int number, int steps) {
    for (int i = 0; i < steps; ++i) tools_.animator.step(sprite(name, number));
}

void Board::set(const std::string& name, int number, int variant, int steps) {
    sprite(name, number).animation.variant = static_cast<std::uint8_t>(variant);
    animate(name, number, steps);
}

void Board::show_at(const std::string& name, int x, int y) {
    engine::Sprite& one = sprite(name);
    one.x = static_cast<std::int16_t>(x);
    one.y = static_cast<std::int16_t>(y);
    tools_.sprites.show(one);
}

void Board::show_line(int x, int y, int width) {
    constexpr int piece = 8;
    show_at("line_left", x, y);
    for (int i = 0; i < width; i += piece) show_at("line", x + i, y);
    show_at("line_right", x + width, y);
}

void Board::clear() {
    for (const std::uint32_t place : places_) tools_.sprite_room.give_back(place);
    places_.clear();
    sprites_.clear();
}

}  // namespace game
