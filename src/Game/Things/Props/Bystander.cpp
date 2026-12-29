#include "Game/Things/Props/Bystander.hpp"

namespace game {

bool Bystander::enter() {
    set_up();
    if (is(PlacedKind::ribbon_stone)) {
        it().flags.looks_left = it().variant == 1;
        it().flags.shares_tiles = true;
    }
    if (!give_own_picture()) return false;

    if (is(PlacedKind::ribbon_stone)) {
        it().sprite.set_order(4);
        start(&Bystander::stand, std::nullopt);
    } else {
        constexpr int above_floor = 5;
        if (!is(PlacedKind::roshi)) it().health = 0;
        start(&Bystander::watch, std::nullopt);
        it().flags.repeats = true;
        it().place.y -= above_floor * parts_of_pixel;
    }
    it().flags.no_hits = it().flags.is_still = it().flags.goes_through = true;
    return true;
}

bool Bystander::give_own_picture() {
    constexpr std::uint8_t dresses = 3;
    switch (static_cast<PlacedKind>(place().kind)) {
        case PlacedKind::ribbon_stone: return give_picture(28, {155, 0});
        case PlacedKind::roshi: return give_picture(30, {173, 0});
        case PlacedKind::bulma: return give_picture(36, {180, it().variant < dresses ? it().variant : std::uint8_t{0}});
        default: {
            // The colours are those of another one of his pictures
            const bool came = give_picture(16, {143, 4});
            it().sprite.show({143, 26});
            return came;
        }
    }
}

}  // namespace game
