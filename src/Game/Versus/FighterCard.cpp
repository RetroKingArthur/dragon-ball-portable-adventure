#include "Game/Versus/FighterCard.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr SpriteLook bar_look{.animation = {206, 16}, .palette = 6, .order = 10, .tiles = 36};
constexpr int right_palette = 7;  // the left one shares the palette of the small picture in the list
constexpr int y = 136;

}  // namespace

FighterCard::FighterCard(const ScreenTools& tools, const FighterLooks& looks, Side side, const Contestant& contestant, std::uint32_t tiles)
    : tools_(tools), looks_(looks), side_(side), contestant_(contestant), tiles_(tiles) {}

bool FighterCard::step(const Input&) {
    if (must_load_) {
        load();
        return true;
    }
    if (shown_fighter_ != contestant_.fighter) {
        if (side_ == Side::left) load_colours(looks_[shown_fighter_], shown_colours_ = false);
        must_load_ = true;
        return true;
    }
    move();
    draw();
    if (shown_colours_ != contestant_.other_colours) load_colours(looks_[shown_fighter_], shown_colours_ = contestant_.other_colours);
    return true;
}

void FighterCard::load() {
    constexpr int left_start = -120;
    constexpr int right_start = 360;
    must_load_ = false;
    shown_fighter_ = contestant_.fighter;
    x_ = side_ == Side::left ? left_start : right_start;
    const FighterLook& look = looks_[shown_fighter_];
    MenuSprites sprites{tools_, tiles_};
    SpriteLook figure = look.figure;
    if (side_ == Side::right) figure.palette = right_palette;
    figure_ = sprites.add(figure);
    name_ = sprites.add(look.name);
    bar_ = sprites.add(bar_look);
    figure_.mirrored = bar_.mirrored = side_ == Side::right;
    load_colours(look, contestant_.other_colours);
}

void FighterCard::load_colours(const FighterLook& look, bool other) {
    engine::Sprite sprite;
    sprite.animation = (other ? look.other_figure : look.figure).animation;
    sprite.palette = side_ == Side::right ? right_palette : look.figure.palette;
    sprite.keeps_tiles = true;
    tools_.animator.step(sprite);
}

void FighterCard::move() {
    constexpr int speed = 24;
    constexpr int right_end = 240;
    x_ = side_ == Side::left ? std::min(x_ + speed, 0) : std::max(x_ - speed, right_end);
}

void FighterCard::draw() {
    constexpr int figure_from_edge = 40;
    constexpr int name_from_edge = 46;
    constexpr int name_below = 10;
    const int inwards = side_ == Side::left ? 1 : -1;
    const auto show = [&](engine::Sprite& sprite, int along, int below) {
        sprite.x = static_cast<std::int16_t>(x_ + inwards * along);
        sprite.y = static_cast<std::int16_t>(y + below);
        tools_.sprites.show(sprite);
    };
    tools_.animator.step(figure_);
    show(figure_, figure_from_edge, 0);
    show(name_, name_from_edge, name_below);
    show(bar_, 0, 0);
}

}  // namespace game
