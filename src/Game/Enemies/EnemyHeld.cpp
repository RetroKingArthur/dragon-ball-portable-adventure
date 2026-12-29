// An enemy that can do nothing for a while: it stands still, is dizzy, waits for its end or is held.
#include "Game/Enemies/Enemy.hpp"

#include "Game/Things/StrikeBits.hpp"

namespace game {

// Dizzy, or caught by the devil's ray

void Enemy::begin_to_stand_still() {
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
    if (!it().more().flies) {
        it().flags.never_falls = false;
        it().flags.falls = true;
    }
    it().flags.holds_still = it().flags.is_still = false;
    it().flags.guards = true;
    end_walls_ahead();
    if (!it().more().keeps_being_hit) it().does[ThingState::body_box] |= strikes::can_be_caught;
    it().shake_time = 7;
}

void Enemy::become_dizzy() {
    if (it().more().in_the_air) return;
    fall_as_usual();
    it().stun = 0;
    it().guard_memory = 0;
    react_with(Reaction::dizzy, it().first_hit_step);
    if (!is(PlacedKind::great_robot)) it().more().stands_firm = false;
    begin_to_stand_still();
    if (it().more().flies) it().gravity = it().fastest_fall = 0;
    it().timer = 128;
}

void Enemy::be_doomed() {
    if (reaction() == Reaction::doomed) return;
    fall_as_usual();
    it().stun = 0;
    react_with(Reaction::doomed, it().first_hit_step);
    it().more().stands_firm = false;
    begin_to_stand_still();
    it().timer = 0;
}

void Enemy::tremble() {
    if (it().flags.goes_through) {
        it().contact = {};
        end_walls_ahead();
    }
    if (it().timer % 8 == 0) it().shake_time = 7;
    if (it().contact.ground) it().speed.y = 0;
}

void Enemy::stagger() {
    tremble();
    if (--it().timer >= 0) return;
    it().shake_x = 0;
    it().does[ThingState::body_box] = 0x40000021;
    it().hits = 0;
    it().flags.guards = false;
    it().more().in_the_air = false;
    recover();
}

void Enemy::wait_for_doom() {
    constexpr int steps = 80;
    tremble();
    if (++it().timer <= steps) return;
    around_.play(400);
    it().health = 0;
    be_flung();
}

// In somebody's hands

int Enemy::next_time_held() {
    if (next_time_ >= times_held_.size()) return it().timer;
    return times_held_[next_time_++];
}

void Enemy::hold(ThingState& by, std::vector<int> times) {
    if (reaction() == Reaction::held) return;
    times_held_ = std::move(times);
    next_time_ = 0;
    it().held_by = around_.name_of(by);
    react_with(Reaction::held, it().first_hit_step);
    if (by.kind != ThingState::Kind::other_grip) {
        it().flags.can_be_struck = false;
        it().flags.strikes = true;
    }
    strike(11, ThingState::body_box);
    it().does[ThingState::body_box] &= ~strikes::can_be_caught;
    it().nothing_from[ThingState::body_box] = 0x1fdff;
    it().does[ThingState::strike_box] = 0;
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
    it().flags.never_falls = it().flags.goes_through = true;
    it().flags.falls = false;
    if (!it().more().cannot_turn) it().flags.is_still = false;
    it().more().stands_firm = false;
    it().push = {};
    it().timer = in_16_bits(next_time_held());
    if (by.kind == ThingState::Kind::other_grip) it().flags.belongs_to_scene = true;
}

void Enemy::be_held() {
    constexpr std::uint32_t holds_somebody = 0x10;
    ThingState& by = *around_.find(it().held_by);
    if (const ThingState* const holder = around_.find(by.owner); holder == nullptr || (holder->more_flags & holds_somebody) == 0) {
        it().push = {-0x200, -0x200};
        return let_go(by);
    }
    if (by.kind != ThingState::Kind::other_grip) {
        const engine::SpriteBox& hand = by.sprite.boxes[ThingState::body_box];
        it().place = {by.place.x + by.ahead(hand.left * parts_of_pixel), by.place.y + hand.top * parts_of_pixel};
    }
    if (--it().timer > 0) return;
    it().timer = in_16_bits(next_time_held());
    if (it().timer >= -1) take_health(by);
    if (it().timer < 0) {
        if (by.kind == ThingState::Kind::other_grip && !it().more().cannot_turn) it().flags.goes_through = false;
        it().push = {in_16_bits(-by.push_x[ThingState::strike_box]), by.push_y[ThingState::strike_box]};
        return let_go(by);
    }
    it().step = static_cast<std::uint8_t>(it().first_hit_step + chance(2));
    machine_stands_still();
}

void Enemy::let_go(ThingState& by) {
    it().flags.belongs_to_scene = it().flags.never_falls = it().flags.strikes = false;
    it().flags.can_be_struck = true;
    be_itself();
    if (!is(PlacedKind::spy_camera)) it().flags.looks_left = by.place.x <= it().place.x;
    if (it().flags.looks_left) it().push.x = in_16_bits(-it().push.x);
    it().held_by = ThingName::nobody;
    it().held_looks = 0;
    if (it().more().cannot_turn) return hit_by(by);
    keep_in_limits();
    if (it().more().is_heavy) {
        it().push.y = 0;
        be_pushed();
    } else {
        be_flung();
    }
}

}  // namespace game
