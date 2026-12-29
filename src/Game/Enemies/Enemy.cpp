#include "Game/Enemies/Enemy.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Levels/Ground.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>
#include <tuple>

namespace game {
namespace {

constexpr int usual_gravity = 40;
constexpr int usual_fastest_fall = 0x300;

}  // namespace

bool Enemy::reels() const {
    using enum Reaction;
    const Reaction now = reaction();
    return now == shaken || now == pushed || now == flung || now == lands || now == lies;
}

void Enemy::react_with(Reaction reaction, std::optional<int> step) {
    reaction_ = reaction;
    start(&Enemy::react, step);
}

void Enemy::go_on(Reaction reaction) {
    switch (reaction) {
        case Reaction::none: return;
        case Reaction::shaken: return be_shaken();
        case Reaction::pushed: return slide();
        case Reaction::flung: return fly();
        case Reaction::lands: return end_landing();
        case Reaction::lies: return lie();
        case Reaction::dizzy: return stagger();
        case Reaction::doomed: return wait_for_doom();
        case Reaction::held: return be_held();
    }
}

void Enemy::fall_as_usual() {
    it().gravity = usual_gravity;
    it().fastest_fall = usual_fastest_fall;
}

void Enemy::slow_down(int by) { it().speed.x = in_16_bits(slowed(it().speed.x, by)); }

void Enemy::go_faster(int by, int fastest) { it().speed.x = in_16_bits(std::clamp(it().speed.x + it().ahead(by), -fastest, fastest)); }

void Enemy::go_faster_down(int by, int fastest) { it().speed.y = in_16_bits(by > 0 ? std::min(it().speed.y + by, fastest) : std::max(it().speed.y + by, -fastest)); }

void Enemy::keep_in_limits() {
    Body body = it().body();
    body.keep_in_limits();
    it().take(body);
}

void Enemy::turn_round() {
    it().speed.x = in_16_bits(-it().speed.x);
    it().flags.looks_left = !it().flags.looks_left;
}

void Enemy::float_freely() {
    it().flags.repeats = it().flags.never_falls = it().flags.goes_through = true;
    it().flags.falls = false;
}

void Enemy::fly_towards(int angle, int speed) {
    const auto at = static_cast<std::size_t>(angle & (engine::full_turn - 1));
    it().set_speed(engine::sine_wave()[at + engine::full_turn / 4] * speed >> 14, engine::sine_wave()[at] * speed >> 14);
}

int Enemy::distance_x() { return std::abs(opponent().place.x - it().place.x); }

bool Enemy::turns_at_ends(int way) {
    const int left = way < 0 ? place().x + way : way > 0 ? place().x : place().x + place().area.x;
    const int right = way < 0 ? place().x : way > 0 ? place().x + way : place().x + place().area.width - place().area.x;
    const int x = it().place.x >> 8;
    if (x > left && x < right) return false;
    it().flags.looks_left = x > left;
    return true;
}

void Enemy::flash_somewhere() {
    const auto beside = [this](int place) { return place + 0x1000 - chance(0x2000); };
    const int x = beside(it().place.x);
    flash_at(around_, &it(), {x, beside(it().place.y)}, {72, 1});
    around_.play(504);
}

int Enemy::pick(int number, std::initializer_list<int> shares) {
    int which = 0;
    for (const int share : shares) {
        if ((number -= share) < 0) return which;
        ++which;
    }
    return -1;
}

bool Enemy::appear(const Appearance& how) {
    set_up();
    use_looks(how.name);
    look_at_player();
    it().set_box(how.box);
    it().first_hit_step = static_cast<std::uint8_t>(how.first_hit_step);
    return give_picture(how.tiles, {static_cast<std::uint16_t>(around_.data().figure(how.name, place().colour)), 0});
}

// It was in a wall, and is not any more
void Enemy::end_walls_ahead() {
    if (it().flags.goes_through && !around_.ground_around(it()).touches_anything(it().body())) it().flags.goes_through = false;
}

void Enemy::be_itself() {
    it().does[ThingState::body_box] = 0x40000021;
    it().nothing_from[ThingState::body_box] = 0x402;
}

void Enemy::remember_hits() {
    constexpr int soon_too_many = 2;
    if (it().hits > soon_too_many) {
        it().guard_memory = 64;
        it().unknown_a9 = it().unknown_aa;
    }
    it().hits = 0;
}

void Enemy::end_as_its_kind_does() {
    it().flags.no_hits = true;
    it().more().in_the_air = false;
    recover();
}

void Enemy::end_or_vanish() {
    if (it().more().ends_in_own_way)
        end_as_its_kind_does();
    else
        it().flags.gone = true;
}

}  // namespace game
