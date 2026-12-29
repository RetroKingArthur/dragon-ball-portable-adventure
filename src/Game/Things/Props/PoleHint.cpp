#include "Game/Things/Props/PoleHint.hpp"

#include "Game/Things/PlayerState.hpp"

namespace game {

bool PoleHint::enter() {
    set_up();
    if (!give_picture(24, {156, 0})) return false;
    it().sprite.set_order(24);
    start(&PoleHint::watch, std::nullopt);
    it().flags.no_hits = it().flags.is_still = it().flags.goes_through = true;
    return true;
}

void PoleHint::take_pole_away() {
    constexpr int pole = 10;
    if (player().character == 0 && !Unlocks::has(around_.save().unlocks.found, pole)) player().abilities &= ~PlayerState::can_use_pole;
}

void PoleHint::leave() {
    take_pole_away();
    PlacedThing::leave();
}

void PoleHint::watch() {
    if (player().character != 0) return;
    const auto& area = place().area;
    it().flags.repeats = opponent().body().is_in_front_of(it().body(), area.x, area.y, area.width, area.height);
    if (it().flags.repeats)
        player().abilities |= PlayerState::can_use_pole;
    else
        take_pole_away();
}

}  // namespace game
