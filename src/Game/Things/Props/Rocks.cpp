#include "Game/Things/Props/Rocks.hpp"

#include "Game/SmallGames/RockCrushing.hpp"
#include "Game/Things/Pictures/Puff.hpp"

namespace game {
namespace {

constexpr int steps_of_mark = 48;
constexpr int stone_colours = 6;  // the palette
constexpr int lands = 208;

// A number of the picture that a mark or a shadow has
void only_to_be_seen(ThingState& it) {
    it.kind = ThingState::Kind::look;
    it.flags.goes_through = it.flags.no_hits = it.flags.is_still = it.flags.stays_when_far = true;
}

void sound_of_hit(Surroundings& around) { around.play((around.tools().random.next() & 1) != 0 ? 204 : 205); }

}  // namespace

bool FallingMark::enter() {
    begin_as_shot();
    me().flags.shares_tiles = true;
    const bool has_room = give_picture(9, {187, 0}, InOrder{4});
    me().sprite.variant = 5;
    if (!has_room) return false;
    only_to_be_seen(me());
    me().flags.looks_left = false;
    me().place.x -= beside_ * parts_of_pixel;
    constexpr int lower_edge = 132;
    me().place.y = (around_.camera().y + lower_edge) * parts_of_pixel;
    return true;
}

void FallingMark::behave() {
    constexpr int longest = 64;
    if (owner() != nullptr) {
        me().flags.hidden = (me().timer & 4) != 0;
        if (++me().timer <= longest) return;
    }
    me().vanish();
}

bool BoulderShadow::enter() {
    begin_as_shot();
    me().flags.shares_tiles = true;
    if (!give_picture(10, {132, 14}, InOrder{24})) return false;
    only_to_be_seen(me());
    me().place.y += 100 * parts_of_pixel;
    return true;
}

void BoulderShadow::behave() {
    if (const ThingState* const boulder = owner(); boulder == nullptr || boulder->contact.ground) me().vanish();
}

bool Boulder::enter() {
    set_up();
    use_looks("boulder");
    look_at_player();
    it().set_box({-10, -8, 10, 20});
    it().first_hit_step = 3;
    if (!give_picture(30, {187, 0})) return false;
    start(&Boulder::fall, 0);
    if (chance(2) != 0) it().flags.looks_left = true;
    it().flags.goes_through = it().flags.falls = true;
    it().set_speed(0, 0);
    it().extra_power[ThingState::strike_box] = 0;
    it().push_x[ThingState::strike_box] = 384;
    it().push_y[ThingState::strike_box] = -544;
    it().does[ThingState::strike_box] = 0x4000001b;
    it().flags.has_struck = false;
    it().contact = {};
    it().health = 440;
    around_.make(std::make_unique<FallingMark>(around_, me(), 12));
    around_.make(std::make_unique<BoulderShadow>(around_, &me()));
    return true;
}

void Boulder::hit_by(ThingState& other) {
    const ThingState* const thrower = around_.find(other.owner);
    const int own_power = other.kind == ThingState::Kind::player ? other.power : thrower != nullptr && thrower->kind == ThingState::Kind::player ? thrower->power : 0;
    const int power = std::max<int>(static_cast<std::int16_t>(other.extra_power[other.flags.uses_strike ? 1 : 0] + own_power - it().defence), 1);
    it().shake_time = 8;
    it().guard_time = 18;
    it().health = static_cast<std::int16_t>(it().health - power);
    it().set_speed(0, 0);
    it().flags.guards = true;

    const Body::Pair where = meeting_point(other);
    const Puff::From beside{(it().place.x - where.x) >> 8, (where.y - it().place.y) >> 8};
    if (chance(2) != 0) debris(around_, me(), beside, Debris::Kind::any_of_three, Debris::Start::flies_up, stone_colours);
    flash_at(around_, &me(), where, {69, 0});
    RockCrushing* const rocks = around_.rock_crushing();
    if (around_.level().mode.story) {
        around_.show_hit(me(), {beside.x, beside.y}, power, false);
    } else if (rocks != nullptr) {
        around_.show_won(me(), {beside.x, beside.y}, 1, false);
        rocks->add_points(10);
    }
    sound_of_hit(around_);
    if (it().health <= 0) {
        it().health = 0;
        if (rocks != nullptr) rocks->add_boulder();
        it().flags.no_hits = true;
    }
    if (it().health <= 127)
        it().step = 2;
    else if (it().health <= 255)
        it().step = 1;
}

bool Boulder::waits_for_mark() {
    if (it().count >= steps_of_mark) return false;
    it().speed.y = 0;
    const bool still = ++it().count < steps_of_mark;
    it().flags.hidden = it().flags.no_hits = it().flags.is_still = still;
    return true;
}

void Boulder::land() {
    it().flags.goes_through = it().flags.is_still = true;
    it().speed.y = 0;
    it().does[ThingState::strike_box] = 0;
    around_.shake(3);
    constexpr Puff::From foot{-24, 20};
    dust(around_, me(), foot);
    it().flags.looks_left = !it().flags.looks_left;
    dust(around_, me(), foot);
    it().flags.looks_left = !it().flags.looks_left;
    debris(around_, me(), foot, Debris::Kind::any_of_two, Debris::Start::flies_up, stone_colours);
    around_.play(lands);
}

// Those with something in them
void Boulder::blink() {
    constexpr std::uint8_t other_colours = 3;
    ++it().path_time;
    if ((it().path_time & 16) != 0) {
        if (it().sprite.palette != other_colours) it().saved_palette = it().sprite.palette;
        it().sprite.palette = other_colours;
    } else if (it().saved_palette != 0) {
        it().sprite.palette = it().saved_palette;
    }
}

void Boulder::fall() {
    constexpr int shows = 32;
    if (it().health <= 0) return break_up();
    if (waits_for_mark()) return;
    if (!it().flags.is_still && it().sprite.y > shows) {
        it().flags.goes_through = false;
        if (it().contact.ground) land();
    }
    if (it().variant != 0) blink();
}

void Boulder::break_up() {
    it().health = 0;
    if (++it().timer <= 4) return;
    for (const int height : {16, 8}) {
        ThingState* const one = flash(around_, &me(), {73, 0});
        if (one == nullptr) continue;
        one->place.x += (15 - chance(32)) * parts_of_pixel;
        one->place.y += (height - 1 - chance(height * 2)) * parts_of_pixel;
    }
    it().vanish();
    for (int i = 0; i < 2; ++i) {
        const Puff::From from{31 - chance(64), 31 - chance(64)};
        debris(around_, me(), from, Debris::Kind::any_of_three, Debris::Start::flies_up, stone_colours);
    }
    if (it().variant == 0) leave_something();
}

void Boulder::leave_something() {
    const auto place = [&](PlacedKind kind, int variant = 0) {
        around_.place({.kind = static_cast<int>(kind), .variant = variant, .x = it().place.x >> 8, .y = (it().place.y - 8 * parts_of_pixel) >> 8});
    };
    int number = chance(16);
    const bool in_story = around_.level().mode.story;
    constexpr int hidden_character = 15;
    if (!in_story && (around_.save().progress.items_stored >> hidden_character & 1) == 0 && chance(64) == 0) return place(PlacedKind::collected, hidden_character);
    const FindsInRocks& finds = around_.data().finds_in_rocks(in_story);
    if ((number -= finds.invincible) < 0) return place(PlacedKind::invincible);
    if ((number -= finds.time) < 0) return place(PlacedKind::time);
    if ((number -= finds.points) >= 0) return;
    for (int i = 0; i < 5; ++i) place(PlacedKind::points);
}

bool Stone::enter() {
    set_up();
    use_looks("stone");
    if (!give_picture(9, {139, 40}, InOrder{15})) return false;
    start(&Stone::fall, 0);
    if (chance(2) != 0) it().flags.looks_left = true;
    if (chance(2) != 0) it().step = 1;
    it().flags.goes_through = it().flags.falls = true;
    it().set_speed(0, 0);
    it().extra_power[ThingState::strike_box] = 0;
    it().push_x[ThingState::strike_box] = 128;
    it().push_y[ThingState::strike_box] = 0;
    it().does[ThingState::strike_box] = 0x40000013;
    it().flags.has_struck = false;
    it().contact = {};
    around_.make(std::make_unique<FallingMark>(around_, me(), 16));
    return true;
}

void Stone::begin_to_break() {
    it().step = 2;
    it().set_speed(0, 0);
    it().flags.no_hits = true;
}

void Stone::hit_by(ThingState& other) {
    begin_to_break();
    it().flags.ended = false;
    const Body::Pair where = meeting_point(other);
    flash_at(around_, &me(), where, {69, 0});
    RockCrushing* const rocks = around_.rock_crushing();
    if (!around_.level().mode.story && rocks != nullptr) {
        around_.show_won(me(), {(it().place.x - where.x) >> 8, (where.y - it().place.y) >> 8}, 1, false);
        rocks->add_points(10);
    }
    debris(around_, me(), {}, Debris::Kind::any_of_two, Debris::Start::flies_up, stone_colours);
    sound_of_hit(around_);
    if (rocks != nullptr) rocks->add_stone();
}

void Stone::fall() {
    constexpr int shows = 8;
    it().speed.x = static_cast<std::int16_t>(slowed(it().speed.x, 4));
    it().flags.hidden = it().flags.no_hits = it().flags.is_still = false;
    if (it().count < steps_of_mark) {
        it().speed.y = 0;
        it().flags.hidden = it().flags.no_hits = it().flags.is_still = true;
        ++it().count;
        return;
    }
    if (it().step == 2) {
        if (it().flags.ended) it().vanish();
        return;
    }
    if (it().sprite.y > shows && it().timer <= 1 && it().contact.ground) {
        around_.shake(1);
        it().set_speed(192, it().timer != 0 ? -464 : -640);
        if (chance(2) != 0) it().speed.x = static_cast<std::int16_t>(-it().speed.x);
        it().flags.falls = true;
        ++it().timer;
        around_.play(lands);
    }
    if (it().flags.has_struck) {
        begin_to_break();
        debris(around_, me(), {}, Debris::Kind::any_of_two, Debris::Start::flies_up, stone_colours);
    }
}

}  // namespace game
