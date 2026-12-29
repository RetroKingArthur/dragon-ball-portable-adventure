#pragma once
// The signs of the buttons, of whatever is played with: beside SELECT and RETURN in the menus, and where a text speaks of a button.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Input/ButtonSign.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"
#include "Game/Texts/TextBooks.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace game {

struct ButtonSigns {
    std::array<engine::ButtonSign, 2> menu;  // confirm, back
    std::array<engine::ButtonSign, 4> text;  // what the texts call {A}, {B}, {L} and {R}: jump, attack, guard, charge
    bool operator==(const ButtonSigns&) const = default;
};

// Paints over the original's own pictures. Whoever shows one of the menus already has to load it again (MenuSprites::show_buttons); texts do so in each step.
class ButtonPictures {
public:
    void forget() { places_.clear(); }  // when another language has other pictures
    void show(const ButtonSigns& signs, const engine::Assets& assets, const TextBooks& books, engine::SpriteData& sprites);

private:
    // One of them, and what the original has there
    struct Place {
        int animation;
        int drawing;
        engine::ButtonSign original;
        std::vector<std::uint8_t> tiles;
        engine::ButtonSign shown;
    };
    void find(const engine::Assets& assets, const TextBooks& books, engine::SpriteData& sprites);

    std::vector<Place> places_;  // first those of the menus, then those of the texts
};

}  // namespace game
