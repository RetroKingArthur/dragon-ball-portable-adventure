#pragma once
// The sprites of the menus. Their tiles are put one after the other into the picture memory.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Menus/PlayerChoices.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>

namespace game {

class MenuSprites {
public:
    enum class Colours { from_menu, own };  // the menu loads one set of colours for everything, or the sprite brings its own

    explicit MenuSprites(const ScreenTools& tools, std::uint32_t first_place = engine::SpriteList::sprite_tiles) : tools_(tools), first_place_(first_place), place_(first_place), signs_(signs_now()) {}

    // All of them are added anew
    void begin_again() { place_ = first_place_; }
    engine::Sprite add(const SpriteLook& look, Colours colours = Colours::from_menu, int priority = 0);
    // As many as there is room for, all with this name
    template <std::size_t count>
    void add_all(std::array<engine::Sprite, count>& sprites, const MenuLayout& layout, const std::string& name) {
        for (std::size_t i = 0; i < count; ++i) sprites[i] = add(layout.sprite(name, static_cast<int>(i)));
    }

    void show(engine::Sprite& sprite, int x, int y);
    void show(engine::Sprite& sprite) { tools_.sprites.show(sprite); }
    bool animate(engine::Sprite& sprite) { return tools_.animator.step(sprite); }
    // Animations that end begin again
    void animate_on(engine::Sprite& sprite) {
        if (!animate(sprite)) sprite.running = engine::Sprite{}.running;
    }
    void animate_and_show(engine::Sprite& sprite, int x, int y) {
        animate(sprite);
        show(sprite, x, y);
    }

    // SELECT and RETURN, which the menus have at the same place. Their signs change when the player takes a keyboard or a controller
    void show_buttons(std::array<engine::Sprite, 2>& buttons);

    std::uint32_t place() const { return place_; }

private:
    static constexpr std::uint32_t tile_size = 32;

    using Signs = std::array<engine::ButtonSign, 2>;
    Signs signs_now() const { return {tools_.choices->sign_of(Action::confirm), tools_.choices->sign_of(Action::back)}; }

    const ScreenTools& tools_;
    std::uint32_t first_place_;
    std::uint32_t place_;
    Signs signs_;  // that are loaded
};

// The sounds that all menus share
namespace menu_sound {
inline constexpr int move = 100;
inline constexpr int choose = 101;
inline constexpr int back = 102;
inline constexpr int start = 103;
inline constexpr int music = 3;
}  // namespace menu_sound

// The next one of `count`, round and round
inline int step_round(int now, int by, int count) { return (now + by + count) % count; }

}  // namespace game
