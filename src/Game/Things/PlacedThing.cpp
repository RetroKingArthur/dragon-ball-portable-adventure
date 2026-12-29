#include "Game/Things/PlacedThing.hpp"

#include "Game/Things/PlayerState.hpp"

#include <algorithm>

namespace game {
namespace {

std::int8_t small(int value) { return static_cast<std::int8_t>(value); }

bool is_enemy(const ThingPlace& place) { return place.kind <= static_cast<int>(PlacedKind::last_boss); }
bool is_boss(const ThingPlace& place) { return is_enemy(place) && place.kind >= static_cast<int>(PlacedKind::first_boss); }

// The settings make these stronger as well
bool has_strength(const ThingPlace& place) {
    const auto kind = static_cast<PlacedKind>(place.kind);
    return is_enemy(place) || kind == PlacedKind::iron_ball || kind == PlacedKind::spy_camera || kind == PlacedKind::spikes;
}

// In the easier game, in which others lose more of their power
int power_kept(int kind) {
    switch (static_cast<PlacedKind>(kind)) {
        case PlacedKind::bear_thief:
        case PlacedKind::yamcha:
        case PlacedKind::round_robot:
        case PlacedKind::walker_robot:
        case PlacedKind::giant_missile:
        case PlacedKind::yamcha_again: return 5;
        case PlacedKind::blue: return 8;
        case PlacedKind::ninja: return 10;
        default: return 0;
    }
}

}  // namespace

void PlacedThing::clear(PlacedState& state) {
    state = {};
    Thing::clear(state);
}

void PlacedThing::set_up(PlacedState& thing, const ThingPlace& place, Surroundings& around) {
    const LevelState& level = around.level();
    thing.kind = ThingState::Kind::placed;
    thing.flags.can_be_struck = true;
    thing.contact.ground = true;
    thing.keep_in(around.space_for(thing));
    const ThingData& data = around.data();
    thing.health = is_enemy(place) ? static_cast<std::int16_t>(data.health(place.kind, level.difficulty)) : std::int16_t{1};
    thing.defence = is_enemy(place) ? small(data.defence(place.kind, level.difficulty)) : std::int8_t{0};
    thing.power = 20;
    if (level.mode.is_easier) {
        thing.power = small(15 + power_kept(place.kind));
        thing.defence = small(thing.defence - (thing.defence >> 1));
    }
    if (level.mode.chosen_level) thing.power = small(thing.power + 7);
    thing.does[ThingState::body_box] = 0x40000021;
    thing.nothing_from[ThingState::body_box] = 0x402;
    thing.does[ThingState::strike_box] = 0x13;
    thing.nothing_from[ThingState::strike_box] = 0x1fdff;
    thing.place = {(place.x + place.start_x) * parts_of_pixel, place.y * parts_of_pixel};
    int strength = place.level;
    if (has_strength(place) && (place.flags & ThingPlace::same_for_all_settings) == 0) {
        strength += level.difficulty;
        if (level.mode.is_easier && strength != 0) --strength;
    }
    thing.level = static_cast<std::uint8_t>(strength);
    thing.variant = static_cast<std::uint8_t>(place.variant);
    thing.opponent = around.name_of(around.player());
    if ((place.flags & ThingPlace::stays_when_far) != 0) thing.flags.stays_when_far = true;
    if (is_boss(place)) {
        if (place.kind == static_cast<int>(PlacedKind::krillin) && thing.variant != 0) return;
        around.player().opponent = around.name_of(thing);
        thing.more().is_boss = true;
        around.show_boss(thing);
    }
    if ((place.flags & ThingPlace::much_stronger) != 0) {
        thing.power = small(thing.power + 30);
        thing.defence = small(thing.defence + 5);
        thing.health = static_cast<std::int16_t>(thing.health * (level.mode.on_the_clock ? 2 : 4));
        if (level.mode.small_fry) thing.flags.stays_when_far = true;
    }
}

void PlacedThing::change(PlacedState& state, std::optional<int> step) {
    if (step) state.step = static_cast<std::uint8_t>(*step);
    state.sprite.speed = 16;
    state.flags.repeats = state.flags.ended = false;
    state.timer = state.count = 0;
    state.path_step = state.path_time = 0;
}

void PlacedThing::count_beaten(PlacedState& state, const ThingPlace& place, Surroundings& around) {
    if (state.health > 0 || state.more().counted) return;
    constexpr ThingPlace::Flag groups[]{ThingPlace::first_group, ThingPlace::second_group, ThingPlace::third_group};
    for (int i = 0; i < 3; ++i)
        if ((place.flags & groups[i]) != 0) around.count_beaten(i);
    state.more().counted = true;
}

void PlacedThing::leave() {
    count_beaten(it(), place_, around_);
    constexpr int found_only_once = 3;
    if (place_.list == ThingPlace::no_list) {
        around_.has_gone(it());
    } else {
        if (place_.list == found_only_once && it().health <= 0) around_.was_found(place_);
        if (place_.list == 0 || it().health > 0) around_.forget(place_);
    }
    Thing::leave();
}

ThingState& PlacedThing::opponent() {
    ThingState* const found = around_.find(it().opponent);
    return found == nullptr ? player() : *found;
}

bool PlacedThing::is_far() {
    if (me().flags.stays_when_far || around_.level().place_mask >= 0) return false;
    const bool closed = around_.level().flags.is_closed;
    const auto space = [&]() -> Area {
        const Area window = around_.window();
        if (!closed) return {window.left - 8, window.top - 8, window.right + 8, window.bottom + 8};
        const auto& [left, top, right, bottom] = me().limits;
        const bool narrow = (is(PlacedKind::soldier) || is(PlacedKind::soldier_2)) && it().more().own_29;
        return narrow ? Area{left + 12, top, right - 10, bottom - 48} : Area{left + 8, top, right - 2, bottom - 48};
    }();
    const auto is_in_column = [&](int x) { return Surroundings::is_inside({x * parts_of_pixel, space.top * parts_of_pixel}, space); };
    const auto is_in_row = [&](int y) { return Surroundings::is_inside({space.left * parts_of_pixel, y * parts_of_pixel}, space); };
    const Body::Pair at{me().place.x >> 8, me().place.y >> 8};
    if (at.x < -0x40) return true;
    // Who is above the level comes down again, except when he leaves it for good
    constexpr int far_above = -256;
    const bool is_outside = at.y >= around_.bottom() || (at.y < far_above && me().speed.y <= 0);
    if (is_outside && !me().flags.may_fall_out) return true;
    if (((place_.flags & ThingPlace::any_column) != 0 || is_in_column(at.x)) && ((place_.flags & ThingPlace::any_row) != 0 || is_in_row(at.y))) return false;
    // It waits for whoever comes back to its place
    const bool can_go_back = !it().more().is_made && !closed && (!me().flags.goes_through || place_.list != ThingPlace::no_list);
    return !(can_go_back && is_in_column(place_.x) && is_in_row(place_.y));
}

void PlacedThing::shake_after_hit() {
    PlacedState& thing = it();
    if (thing.shake_time == 0) return;
    if (thing.more().is_machine) {
        if (thing.shake_time == 8 && thing.saved_palette == 0) thing.saved_palette = std::exchange(thing.sprite.palette, metal_palette);
        if (thing.shake_time == 4 && thing.saved_palette != 0) thing.sprite.palette = std::exchange(thing.saved_palette, std::uint8_t{0});
    }
    if (thing.shake_time <= 8) thing.shake_x = small(around_.data().shaking(8 - thing.shake_time));
    if (--thing.shake_time == 0) thing.shake_x = 0;
}

void PlacedThing::count_times_down() {
    PlacedState& thing = it();
    if (thing.hits_time != 0) {
        if (!thing.more().in_the_air) --thing.hits_time;
        if (thing.hits_time == 0) thing.hits = 0;
    }
    shake_after_hit();
    if (thing.unknown_a9 != 0) {
        --thing.unknown_a9;
    } else {
        constexpr std::uint8_t longest = 128;
        thing.guard_memory = std::min(thing.guard_memory, longest);
        if (thing.guard_memory != 0 && !thing.flags.guards && --thing.guard_memory == 0) thing.guarded = 0;
    }
    if (thing.guard_time != 0) thing.flags.guards = --thing.guard_time != 0 || reels();
    if (thing.safe_time != 0 && --thing.safe_time == 0) {
        thing.nothing_from[ThingState::body_box] = 0x402;
        thing.does[ThingState::body_box] = 0x40000021;
    }
}

void PlacedThing::go_on_unless_stopped() {
    PlacedState& thing = it();
    if (thing.stops_for != 0) {
        if (--thing.stops_for != 0) {
            thing.shake_x = small(around_.data().shaking(5 - thing.stops_for));
            return;
        }
        thing.shake_x = 0;
    }
    behave_and_move();
    if (const auto now = look()) thing.sprite.show(*now);
    if (thing.stops_for != 0) thing.flags.holds_still = false;
}

bool PlacedThing::step(const Input&) {
    PlacedState& thing = it();
    if (!around_.everybody_stops() && !around_.most_stop()) {
        if (!goes_on()) return false;
        if (is_far()) thing.flags.gone = true;
    }
    thing.place.x = around_.go_round(thing.place.x);
    if (!waits()) {
        count_times_down();
        go_on_unless_stopped();
        if (thing.stun != 0 && around_.level().steps % 4 == 0) --thing.stun;
    } else if (thing.guard_time != 0) {
        thing.flags.guards = true;
    }
    if (thing.sprite.animation != 0) {
        animate();
        const bool blinks_now = (thing.safe_time & 2) != 0;
        if (!blinks_now) show_at(thing.place);
    }
    constexpr std::uint32_t everything = 0xffff;
    if (thing.safe_time != 0) thing.nothing_from[ThingState::body_box] = everything;
    if (thing.more().is_solid) around_.add_solid(thing);
    around_.add_to_hits(thing);
    return true;
}

bool PlacedThing::follow(const Path& path) {
    PlacedState& thing = it();
    const auto here = [&]() -> const PathStep& { return path.at(thing.path_step); };
    bool arrived = false;
    if (thing.path_time >= here().steps) {
        if (here().ends) {
            thing.set_speed(0, 0);
            thing.flags.repeats = here().repeats;
            return true;
        }
        arrived = here().again;
        thing.path_step = arrived ? std::uint8_t{0} : static_cast<std::uint8_t>(thing.path_step + 1);
        thing.path_time = 0;
    }
    if (thing.path_time++ != 0) return arrived;

    const PathStep& now = here();
    if (!now.keeps_speed_x) thing.speed.x = static_cast<std::int16_t>(now.same_for_both_sides ? now.speed_x : thing.ahead(now.speed_x));
    if (!now.keeps_speed_y) {
        thing.speed.y = static_cast<std::int16_t>(now.speed_y);
        if (thing.speed.y < 0 && !thing.flags.never_falls) thing.flags.falls = true;
    }
    if (now.look) {
        thing.step = static_cast<std::uint8_t>(*now.look);
        thing.flags.repeats = now.repeats;
    }
    if (now.turns) thing.flags.looks_left = !thing.flags.looks_left;
    thing.flags.hidden = now.hidden;
    if (now.sound != 0) around_.play(now.sound);
    constexpr int flash = 8;
    if (now.effect == flash)
        around_.flash();
    else if (now.effect != 0)
        around_.shake(now.effect);
    return arrived;
}

}  // namespace game
