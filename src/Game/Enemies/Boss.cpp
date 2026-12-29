#include "Game/Enemies/Boss.hpp"

#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/Pictures/Puff.hpp"

namespace game {
namespace {
constexpr std::uint32_t what_bodies_do = 0x40000021;
constexpr std::uint32_t not_touched_by_any = 2;
}  // namespace

bool Boss::come(const Entrance& how) {
    set_up();
    use_looks(how.looks);
    look_at_player();
    it().set_box(how.box);
    it().first_hit_step = static_cast<std::uint8_t>(how.first_hit_step);
    it().flags.stays_when_far = true;
    return give_picture(how.tiles, how.picture, Colours::own);
}

void Boss::show_fury(const char* colours) {
    it().nothing_from[ThingState::body_box] += not_touched_by_any;
    it().does[ThingState::body_box] = 0;
    flicker(around_, it(), around_.data().flicker(colours), ColourFlicker::Kind::until_stopped);
}

void Boss::end_fury() {
    it().nothing_from[ThingState::body_box] -= not_touched_by_any;
    it().does[ThingState::body_box] = what_bodies_do;
    it().more().own_28 = false;
    stop_flicker(around_, it());
}

void Boss::take_own_colours() {
    if (it().saved_palette != 0) it().sprite.palette = it().saved_palette;
}

void Boss::show_fury_once(const char* colours) {
    if (!is_furious() || it().more().own_29) return;
    show_fury(colours);
    it().more().own_29 = true;
}

void Boss::end_shown_fury() {
    if (!is_furious() || !it().more().own_29) return;
    it().more().own_29 = false;
    take_own_colours();
    end_fury();
}

void Boss::forget_hits() {
    it().guard_memory = 0;
    it().stun = 0;
}

void Boss::guard() {
    const Guarding how = guarding();
    start(&Boss::guard_on, how.step);
    it().flags.guards = true;
    it().flags.repeats = how.moves;
    it().speed.x = 0;
    if (!how.stays_in_air) it().speed.y = 0;
    it().timer = static_cast<std::int16_t>(how.steps);
    ++it().count;
    ++it().guarded;
}

void Boss::guard_on() {
    ++it().guard_memory;
    if (!guarding().stays_in_air) do_not_sink();
    it().shake_x = static_cast<std::int8_t>(around_.data().shaking((16 - it().timer) >> 1));
    if (--it().timer != 0) return;
    it().flags.guards = false;
    it().shake_x = 0;
    if (it().guarded < guarding().too_often) return go_on_after_guard();
    if (forgets_hits()) forget_hits();
    it().more().own_28 = true;
    strike_back();
}

bool Boss::is_at_limit(int near) {
    const int x = it().place.x >> 8;
    return it().flags.looks_left ? x - it().limits[0] <= near : it().limits[2] - x <= near;
}

void Boss::begin_next_path() {
    ++it().timer;
    it().path_step = it().path_time = 0;
}

void Boss::begin_right_here(Body::Pair place) {
    it().place = place;
    recover();
}

void Boss::strike_ground() {
    struct Smoke {
        Puff::From from;
        int speed;
        int acceleration;
    };
    for (const Smoke& one : {Smoke{{24, 25}, 112, -17}, Smoke{{32, 27}, 128, -18}, Smoke{{38, 23}, 144, -19}, Smoke{{46, 21}, 112, -16}})
        puff(around_, it(), one.from, Puff::moving({69, 2}, {0, one.speed}, {0, one.acceleration}, around_));
    for (const int x : {42, 38, 24}) debris(around_, it(), {x, 23}, Debris::Kind::any_of_three, Debris::Start::flies_up);
    around_.play(610);
}

}  // namespace game
