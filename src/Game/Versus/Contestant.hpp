#pragma once
// One of the two in a fight, and how the eight who can fight look on the screens before it.
#include "Game/Menus/MenuLayout.hpp"

#include <array>
#include <string>
#include <vector>

namespace game {

enum class Side : std::uint8_t { left, right };

struct FighterLook {
    struct Portrait {
        std::string picture;
        bool mirrored = false;
        int from = 0;  // it slides in
        int to = 0;
        int palette = 0;
    };
    static constexpr std::size_t count = 8;

    int number = 0;  // what the rest of the game calls him
    SpriteLook figure;
    SpriteLook other_figure;  // in his other colours
    SpriteLook name;
    std::array<Portrait, 2> portraits;  // for each side
    std::vector<engine::Colour> colours;
    std::vector<engine::Colour> other_colours;
};
using FighterLooks = std::vector<FighterLook>;

FighterLooks read_fighter_looks(const engine::Assets& assets);
// The place of a fighter in this list
std::size_t place_of_fighter(const FighterLooks& looks, int number);

// What has been chosen for one side
struct Contestant {
    std::size_t fighter = 0;  // his place in the list
    bool other_colours = false;
    int health = 1;
    bool chooses_health = false;
};

}  // namespace game
