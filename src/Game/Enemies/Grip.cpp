#include "Game/Enemies/Grip.hpp"

#include "Game/Things/PlacedState.hpp"

#include <algorithm>

namespace game {

bool Grip::enter() {
    begin_as_look();
    me().kind = ThingState::Kind::grip;
    me().sprite.set_up(ThingSprite::first_tile, 0, {0, 0}, 1, {.priority = 2, .keeps_colours = true, .keeps_tiles = true});
    ThingState::Flags& flags = me().flags;
    flags.hidden = flags.stays_when_far = flags.is_still = flags.never_falls = flags.goes_through = flags.can_be_struck = true;
    constexpr std::uint32_t all_but_the_player = 0x1f9f8;
    me().nothing_from[ThingState::body_box] = me().nothing_from[ThingState::strike_box] = all_but_the_player;
    return true;
}

void Grip::hit_by(ThingState& other) {
    if (other.kind != ThingState::Kind::player) return;
    me().target = around_.name_of(other);
    static_cast<PlacedState*>(owner())->more().has_caught = true;
    me().flags.no_hits = true;
}

void Grip::close() {
    me().target = ThingName::nobody;
    me().flags.no_hits = true;
}

void Grip::hold(const PlacedState& who) {
    std::vector<int> times = plan_.times;
    if (plan_.follows_age) {
        me().flags.picture_was_lost = true;
        me().age = who.age;
        times[0] = std::max(times[0] - (who.age >> 4), 1);
    }
    if (around_.hold_player(me(), times) || plan_.shown_by) close();
}

void Grip::behave() {
    auto* const who = static_cast<PlacedState*>(owner());
    if (who == nullptr) {
        me().flags.gone = true;
        return;
    }
    who->more().has_caught = false;
    me().place = who->place;
    me().flags.looks_left = who->flags.looks_left;
    me().flags.repeats = who->flags.repeats;
    me().flags.has_struck = false;
    const bool is_busy = who->step > plan_.reaches && who->step <= plan_.last;
    me().sprite.show(around_.data().looks(plan_.looks)[is_busy ? static_cast<std::size_t>(who->step - plan_.reaches) : 0]);
    const bool is_first = who->step == plan_.reaches + 1;
    if (is_first && me().target != ThingName::nobody) return hold(*who);
    if (who->step != plan_.reaches) {
        const auto& shown = plan_.shown_by;
        if (shown && !is_first && (who->sprite.variant < shown->first || who->sprite.variant > shown->last)) me().flags.gone = true;
        return close();
    }
    if (plan_.follows_age && me().flags.no_hits) me().sprite.begin_again();
    me().flags.no_hits = false;
    me().target = ThingName::nobody;
}

}  // namespace game
