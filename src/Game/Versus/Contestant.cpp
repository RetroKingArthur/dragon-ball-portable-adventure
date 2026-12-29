#include "Game/Versus/Contestant.hpp"

#include <algorithm>

namespace game {
namespace {

FighterLook::Portrait read_portrait(const engine::Json& entry) {
    return {entry["picture"].text(), entry["mirrored"].yes(), entry["from"].whole(), entry["to"].whole(), entry["palette"].whole()};
}

}  // namespace

FighterLooks read_fighter_looks(const engine::Assets& assets) {
    const engine::Json table = assets.table("fighters");
    FighterLooks looks;
    for (const engine::Json& entry : table.list())
        looks.push_back({.number = entry["number"].whole(),
                         .figure = read_sprite_look(entry["figure"]),
                         .other_figure = read_sprite_look(entry["other_figure"]),
                         .name = read_sprite_look(entry["name"]),
                         .portraits = {read_portrait(entry["left"]), read_portrait(entry["right"])},
                         .colours = engine::read_colours(entry["colours"]),
                         .other_colours = engine::read_colours(entry["other_colours"])});
    return looks;
}

std::size_t place_of_fighter(const FighterLooks& looks, int number) {
    return static_cast<std::size_t>(std::ranges::find(looks, number, &FighterLook::number) - looks.begin());
}

}  // namespace game
