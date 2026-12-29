// What an enemy does after a hit until it goes on as its kind does: it shakes, flies, falls, lies there, is dizzy or held.
#include "Game/Enemies/Enemy.hpp"

#include "Game/Levels/Ground.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <tuple>

namespace game {
namespace {

constexpr int falls_down = 208;
constexpr int explodes = 504;

}  // namespace

// Shaken by a hit, for a moment

void Enemy::be_shaken() {
    constexpr int steps = 7;
    PlacedFlags& more = it().more();
    if (++it().timer <= steps) return;
    it().flags.is_still = false;
    if (more.is_machine && it().saved_palette != 0) it().sprite.palette = std::exchange(it().saved_palette, std::uint8_t{0});
    if (more.drops_weapon) {
        more.drops_weapon = false;
        drop_weapon();
    }
    it().shake_x = 0;
    const bool is_beaten = it().health <= 0;
    if (!(more.flung && !more.is_heavy) && !is_beaten) {
        if (more.is_heavy) it().push = {in_16_bits(it().push.x >> 1), 0};
        return be_pushed();
    }
    if (more.cannot_turn) {
        if (more.flung && !more.is_heavy && more.is_machine) flash(around_, &it(), {72, 2});
        return end_or_vanish();
    }
    if (is_beaten && !(more.flung && !more.is_heavy) && more.ends_in_own_way) return end_as_its_kind_does();
    constexpr int never_bounces = 4;
    if (be_flung() && it().health <= 0) it().timer = never_bounces;
}

void Enemy::be_pushed() {
    PlacedFlags& more = it().more();
    more.hits_others_in_flight = false;
    if (more.ends_in_own_way && it().health <= 0) return end_as_its_kind_does();
    if (!more.cannot_turn && it().health <= 0) {
        if (be_flung()) it().timer = 4;
        return;
    }
    react_with(Reaction::pushed, std::nullopt);
    if (!more.cannot_turn) it().speed = it().push;
    it().flags.is_still = false;
    it().push = {};
}

void Enemy::slide() {
    if (it().timer > 4) slow_down(26);
    if (it().timer == 16) it().hits = 0;
    ++it().timer;
    if (it().timer <= 22 && (it().timer <= 10 || it().speed.x != 0)) return;
    it().flags.guards = false;
    it().speed.x = 0;
    fall_as_usual();
    remember_hits();
    it().does[ThingState::body_box] &= ~strikes::can_be_caught;
    it().more().in_the_air = false;
    recover();
}

// Flung away

bool Enemy::be_flung() {
    PlacedFlags& more = it().more();
    if (more.ends_in_own_way && it().health <= 0) {
        more.hits_others_in_flight = false;
        end_as_its_kind_does();
        return false;
    }
    if (more.cannot_turn) {
        more.hits_others_in_flight = false;
        if (it().health > 0)
            be_pushed();
        else
            react_with(Reaction::shaken, it().first_hit_step);
        return false;
    }
    fall_as_usual();
    react_with(Reaction::flung, it().first_hit_step + 2);
    machine_stands_still();
    more.flung = false;
    more.in_the_air = true;
    it().flags.is_still = it().flags.never_falls = false;
    it().flags.falls = true;
    it().speed = std::exchange(it().push, {});
    it().fastest_fall = std::max(it().fastest_fall, it().speed.y);
    it().set_acceleration(0, 0);
    end_walls_ahead();
    if (more.drops_weapon) {
        more.drops_weapon = false;
        drop_weapon();
    }
    if (it().speed.y < -0x400) more.flung_high = true;
    it().nothing_from[ThingState::body_box] |= 0x10008;
    if (more.hits_others_in_flight) {
        more.hits_others_in_flight = false;
        around_.make(std::make_unique<FlungBody>(around_, &it()));
    }
    return true;
}

void Enemy::fly() {
    constexpr int bounced = 4;  // of `count`
    constexpr int below = 16;
    if (it().flags.goes_through) {
        keep_in_limits();
        it().contact = {};
        end_walls_ahead();
    }
    if (!it().flags.is_still) slow_down(16);
    if (it().health > 0 && it().more().flies && it().speed.y > 0x80 && place().y + below < it().place.y >> 8) return find_its_height();
    if (it().count == bounced) {
        if (it().contact.ground) {
            around_.play(falls_down);
            lie_down();
        } else if (it().contact.ceiling) {
            it().speed.y = 0x60;
        }
        return;
    }
    if (it().step == it().first_hit_step + 2 && it().flags.ended) {
        it().step = static_cast<std::uint8_t>(it().first_hit_step + 3);
        it().count = 3;
        machine_stands_still();
    }
    if (it().flags.is_still) {
        if (++it().timer > 4) it().flags.is_still = it().flags.never_falls = false;
    } else if (it().contact.ground) {
        return bounce_from_ground();
    }
    if (it().contact.ceiling) it().speed.y = 0x60;
    if (it().timer == 0 && !it().more().flies && it().contact.wall_behind) bounce_from_wall();
}

void Enemy::calm_down() {
    if (!can_guard() || it().stun > 0x200) it().stun = 0;
    it().flags.guards = false;
    it().does[ThingState::body_box] &= ~strikes::can_be_caught;
    remember_hits();
    it().flags.no_hits = false;
}

void Enemy::find_its_height() {
    fall_as_usual();
    calm_down();
    it().flags.strikes = false;
    it().flags.can_be_struck = true;
    be_itself();
    it().more().flung_high = it().more().in_the_air = false;
    recover();
}

void Enemy::jump_up_again() {
    it().speed.y = in_16_bits(-(it().speed.y >> 1));
    it().step = static_cast<std::uint8_t>(it().first_hit_step + 4);
    it().count = 4;
    machine_stands_still();
}

void Enemy::bounce_from_ground() {
    it().flags.no_hits = it().flags.falls = true;
    around_.play(falls_down);
    machine_shakes();
    around_.shake(2);
    jump_up_again();
    it().speed.y = std::max(it().speed.y, std::int16_t{-0x1e0});
    it().speed.x = std::clamp(it().speed.x, std::int16_t{-0x280}, std::int16_t{0x280});
}

void Enemy::bounce_from_wall() {
    fall_as_usual();
    const bool falls_at_once = chance(2) == 0;
    around_.play(falls_down);
    if (falls_at_once) return land();
    around_.shake(2);
    it().speed.x = in_16_bits(-it().speed.x);
    it().flags.is_still = it().flags.never_falls = true;
    it().speed.y = std::max(it().speed.y, std::int16_t{0x100});
    machine_shakes();
}

void Enemy::cannot_be_hit() {
    be_itself();
    it().flags.strikes = false;
    it().flags.can_be_struck = it().flags.no_hits = true;
}

// Down a wall

void Enemy::land() {
    fall_as_usual();
    react_with(Reaction::lands, it().first_hit_step + 6);
    machine_stands_still();
    around_.shake(2);
    cannot_be_hit();
    it().set_speed(0, 0);
    machine_shakes();
}

void Enemy::end_landing() {
    slow_down(16);
    if (it().timer <= 15) {
        ++it().timer;
        it().speed.y = std::min(it().speed.y, std::int16_t{0});
        return;
    }
    if (!it().contact.ground) return;
    machine_shakes();
    around_.play(falls_down);
    if (it().count == 4) return lie_down();
    around_.shake(2);
    jump_up_again();
}

// On the ground

void Enemy::lie_down() {
    fall_as_usual();
    react_with(Reaction::lies, it().first_hit_step + 5);
    machine_stands_still();
    if (!around_.level().flags.flies) {
        it().flags.looks_left = !it().flags.looks_left;
        puff(around_, it(), {-8, 0}, Puff::trail());
        it().flags.looks_left = !it().flags.looks_left;
    }
    it().more().in_the_air = it().more().flung_high = false;
    cannot_be_hit();
    around_.shake(2);
    it().flags.is_still = false;
    it().set_speed(it().speed.x >> 1, 0);
    machine_shakes();
}

void Enemy::lie() {
    constexpr int gets_up = 7;  // of `count`
    slow_down(16);
    ++it().timer;
    if (it().count == gets_up) {
        if (it().timer > 8 && it().flags.ended) return get_up();
    } else if (it().timer > 24) {
        it().speed.x = 0;
        if (it().health <= 0) {
            lie_beaten();
            if (it().flags.gone) return;
        } else {
            it().timer = 0;
            it().step = static_cast<std::uint8_t>(it().first_hit_step + 7);
            machine_stands_still();
            it().count = gets_up;
        }
    }
    if (it().more().is_machine && it().health <= 0) explode_while_lying();
}

void Enemy::get_up() {
    calm_down();
    it().nothing_from[ThingState::body_box] = 0x402;
    it().more().in_the_air = false;
    recover();
}

void Enemy::vanish_in_smoke() {
    constexpr int begins = 27;
    constexpr int then = 44;
    PlacedFlags& more = it().more();
    switch (static_cast<PlacedKind>(place().kind)) {
        case PlacedKind::goku:
        case PlacedKind::yamcha_again:
        case PlacedKind::krillin_again:
            if (place().colour != 0) more.is_boss = false;
            break;
        case PlacedKind::big_demon:
            more.is_boss = false;
            if (it().timer != begins) break;
            flash(around_, &it(), {75, 0});
            around_.play(505);
            it().timer = then;
            break;
        case PlacedKind::ninja: {
            more.is_boss = false;
            more.unknown_14 = true;
            if (it().variant != 0 || it().timer != begins) break;
            constexpr Body::Pair places[]{{0, 0}, {-0x1000, 0x1800}, {0x1000, 0x1800}};
            for (const Body::Pair beside : places)
                if (ThingState* const one = flash(around_, &it(), {73, 0}); one != nullptr) {
                    one->place.x += beside.x;
                    one->place.y += beside.y;
                }
            around_.play(explodes);
            it().timer = then;
            break;
        }
        default: break;
    }
}

void Enemy::lie_beaten() {
    it().hits = 0;
    vanish_in_smoke();
    const PlacedFlags& more = it().more();
    if (more.is_boss) {
        constexpr int time = 128;
        if (it().timer == time) count_beaten(it(), place(), around_);
        return;
    }
    if (!more.is_machine) it().flags.hidden = (it().timer & 2) != 0;
    if (it().timer <= 48) return;
    if (more.is_machine) {
        flash(around_, &it(), {72, 2});
        around_.play(explodes);
    }
    it().flags.gone = true;
}

void Enemy::explode_while_lying() {
    if (it().path_time % 32 == 0) {
        const Body::Pair where{it().place.x + 0x1000 - chance(0x2000), it().place.y + 0x1000 - chance(0x2000)};
        flash_at(around_, &it(), where, {72, 1});
        around_.play(explodes);
    }
    if (it().path_time % 8 == 0) it().shake_time = 8;
    ++it().path_time;
}

bool FlungBody::enter() {
    begin_as_shot();
    me().sprite.flags.keeps_colours = me().sprite.flags.keeps_tiles = true;
    me().sprite.order = 0;
    me().sprite.palette = 1;
    me().flags.hidden = me().flags.stays_when_far = me().flags.is_still = me().flags.never_falls = me().flags.goes_through = true;
    me().flags.no_hits = me().flags.can_be_struck = false;
    me().flags.strikes = true;
    strike(11);
    me().nothing_from[ThingState::body_box] = 0xffff;
    me().target = around_.name_of(around_.player());
    me().power = around_.player().power;
    return true;
}

void FlungBody::behave() {
    const ThingState* const enemy = owner();
    const ThingState* const thrower = around_.find(me().target);
    if (thrower == nullptr || enemy == nullptr || !around_.is_flung(*enemy)) {
        me().flags.gone = me().flags.no_hits = true;
        return;
    }
    const engine::SpriteBox& from = enemy->sprite.boxes[ThingState::body_box];
    engine::SpriteBox& box = me().sprite.boxes[ThingState::strike_box];
    std::tie(box.left, box.right) = std::minmax({from.left, from.right});
    std::tie(box.top, box.bottom) = std::minmax({from.top, from.bottom});
    box.kind = 0;
    me().place = enemy->place;
    me().flags.looks_left = thrower->flags.looks_left;
    me().flags.belongs_to_scene = thrower->flags.belongs_to_scene;
}

}  // namespace game
