#include "Game/Menus/MenuSprites.hpp"

#include <utility>

namespace game {

engine::Sprite MenuSprites::add(const SpriteLook& look, Colours colours, int priority) {
    engine::Sprite sprite;
    sprite.animation = look.animation;
    sprite.order = look.order;
    sprite.priority = priority;
    sprite.palette = look.palette;
    sprite.place = place_;
    sprite.keeps_colours = colours == Colours::from_menu;
    animate(sprite);
    place_ += static_cast<std::uint32_t>(look.tiles) * tile_size;
    return sprite;
}

void MenuSprites::show(engine::Sprite& sprite, int x, int y) {
    sprite.x = static_cast<std::int16_t>(x);
    sprite.y = static_cast<std::int16_t>(y);
    show(sprite);
}

void MenuSprites::show_buttons(std::array<engine::Sprite, 2>& buttons) {
    Signs now = signs_now();
    const bool is_new = now != signs_;
    signs_ = std::move(now);
    for (engine::Sprite& button : buttons) {
        if (!is_new) continue;
        button.running = engine::Sprite{}.running;  // begins again, and loads its tiles
        animate(button);
    }
    show(buttons[0], 177, 20);
    show(buttons[1], 177, 36);
}

}  // namespace game
