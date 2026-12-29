#include "Game/Menus/ButtonPictures.hpp"

#include "Game/Menus/MenuLayout.hpp"
#include "Game/Menus/SignDrawing.hpp"

#include <algorithm>
#include <span>

namespace game {

using Kind = engine::ButtonSign::Kind;

void ButtonPictures::find(const engine::Assets& assets, const TextBooks& books, engine::SpriteData& sprites) {
    const MenuLayout menu(assets, "main-menu");  // all menus have the same two pictures: SELECT is the first, RETURN the second
    const auto add = [&](engine::AnimationName look, const engine::ButtonSign& sign) {
        const int drawing = sprites.first_look(look).drawing;
        const std::span<std::uint8_t> tiles = sprites.drawing_to_change(look.number, drawing);
        places_.push_back({look.number, drawing, sign, {tiles.begin(), tiles.end()}, sign});
    };
    add(menu.sprite("buttons", 0).animation, {Kind::round, "A"});
    add(menu.sprite("buttons", 1).animation, {Kind::round, "B"});
    add(books.find("{A}")->animation, {Kind::round, "A"});
    add(books.find("{B}")->animation, {Kind::round, "B"});
    add(books.find("{L}")->animation, {Kind::shoulder, "L"});
    add(books.find("{R}")->animation, {Kind::shoulder, "R"});
}

void ButtonPictures::show(const ButtonSigns& signs, const engine::Assets& assets, const TextBooks& books, engine::SpriteData& sprites) {
    if (places_.empty()) find(assets, books, sprites);
    for (std::size_t i = 0; i < places_.size(); ++i) {
        Place& place = places_[i];
        const bool is_in_menu = i < signs.menu.size();
        const engine::ButtonSign& sign = is_in_menu ? signs.menu[i] : signs.text[i - signs.menu.size()];
        if (sign == place.shown) continue;
        place.shown = sign;
        const std::span<std::uint8_t> tiles = sprites.drawing_to_change(place.animation, place.drawing);
        if (sign == place.original)
            std::ranges::copy(place.tiles, tiles.begin());
        else if (is_in_menu)
            draw_menu_sign({tiles, 4}, sign);  // it begins with a piece of 32 x 16 pixels
        else
            draw_text_sign({tiles, 2}, sign);
    }
}

}  // namespace game
