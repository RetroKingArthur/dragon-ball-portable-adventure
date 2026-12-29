// What a hit does to an enemy at once: less health, a push, and something that it leaves.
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

constexpr int explodes = 504;

}  // namespace

void Enemy::hit_by(ThingState& other) {
    const Blow blow(other);
    PlacedFlags& more = it().more();
    if (more.stops_shots && blow.does(strikes::is_shot)) {
        other.contact.ground = true;
        return;
    }
    if (blow.does(strikes::dooms) && can_recover()) {
        around_.ray_has_hit(other, it());
        if (!more.safe_from_ray) be_doomed();
        return;
    }
    if (blow.does(strikes::makes_dizzy) && can_recover()) {
        if (it().flags.looks_left == other.flags.looks_left || more.never_dizzy) return;
        become_dizzy();
        constexpr int long_time = 360;
        if (place().kind < static_cast<int>(PlacedKind::first_boss)) it().timer = long_time;
        return;
    }
    if (blow.does(strikes::hurts_and_makes_dizzy) && can_recover() && !more.never_dizzy && it().health >= 0) {
        take_health(other);
        if (it().health > 0) return become_dizzy();
    }
    if (blow.does(strikes::does_nothing) && !blow.does(strikes::hurts_and_makes_dizzy)) return;
    if (!more.cannot_turn && !more.stands_firm && !is(PlacedKind::spy_camera)) turn_to(other);
    if (!blow.does(strikes::of_grip) && guards_against(other)) return;

    take_health(other);
    if (blow.does(strikes::is_shot)) {
        add_stun(std::min(std::max(blow.power(), 0) + 28, 400));
        it().hits_time = 23;
        if (it().health > 0 && it().stun <= 0x100) return;
    }
    be_moved_by(blow);
    if (!blow.does(strikes::no_stun)) be_stunned_by(blow);
    prepare_fall(blow);
    if (more.stands_firm && it().health > 0) return;

    react_with(Reaction::shaken, it().first_hit_step + chance(2));
    machine_stands_still();
    if (!more.keeps_being_hit) it().does[ThingState::body_box] |= strikes::can_be_caught;
    constexpr std::uint8_t metal = 3;
    if (more.is_machine && it().saved_palette == 0) it().saved_palette = std::exchange(it().sprite.palette, metal);
}

// To whoever has thrown it, or to the shot itself
void Enemy::turn_to(const ThingState& other) {
    if (const ThingState* const thrower = around_.find(other.owner); thrower != nullptr)
        for (const ThingState* const who : {thrower, &other})
            if (who->place.x != it().place.x) {
                it().flags.looks_left = who->place.x < it().place.x;
                return;
            }
    it().flags.looks_left = !other.flags.looks_left;
}

bool Enemy::guards_against(ThingState& other) {
    if (it().more().stands_firm || !can_guard() || it().health <= 0 || it().guard_memory == 0 || it().hits != 0) return false;
    guard();
    if (it().more().stands_firm || !it().flags.guards) return false;
    flash_at(around_, &it(), meeting_point(other), {79, 0});
    around_.play(211);
    return true;
}

void Enemy::add_stun(int more) { it().stun = in_16_bits(std::min(it().stun + more, longest_stun)); }

void Enemy::be_moved_by(const Blow& blow) {
    it().guard_time = 18;
    if (it().more().stands_firm) return;
    if (blow.does(strikes::hard)) it().more().flung = true;
    it().push = {in_16_bits(-blow.by.push_x[blow.box]), blow.by.push_y[blow.box]};
    it().flags.holds_still = false;
    it().flags.is_still = true;
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
}

void Enemy::be_stunned_by(const Blow& blow) {
    PlacedFlags& more = it().more();
    int stun = std::max(blow.power(), 0) + 28;
    if (can_guard()) {
        if (!around_.level().mode.is_easier) stun *= 2;
        if (blow.does(strikes::hard)) stun *= 2;
    }
    add_stun(std::min(stun, 400));
    if (more.stands_firm) return;
    if (it().stun > (can_guard() ? 0x200 : 0x100)) {
        be_pushed_at_least();
        more.flung = true;
    }
    if ((more.is_heavy || (can_guard() && it().guard_memory == 0)) && it().stun > 0x100) {
        it().guard_memory = 128;
        it().stun = in_16_bits(it().stun / 2);
        if (!blow.does(strikes::hard)) more.flung = false;
    }
}

void Enemy::be_pushed_at_least() {
    if (std::abs(it().push.x) < 160) it().push.x = -0x200;
    if (it().push.y == 0) it().push.y = -0x200;
}

void Enemy::prepare_fall(const Blow& blow) {
    PlacedFlags& more = it().more();
    if (more.flung) {
        if (blow.does(strikes::flings_at_others)) more.hits_others_in_flight = true;
    } else if (it().health <= 0) {
        more.flung = true;
        be_pushed_at_least();
    }
    if (it().flags.looks_left) it().push.x = in_16_bits(-it().push.x);
    if (!more.in_the_air) return;
    more.flung = true;
    if ((it().push.y >= -0x400 || more.flung_high) && it().push.y < 0 && it().push.y < it().speed.y) it().push.y = it().speed.y;
    it().speed.y = std::max(it().speed.y, std::int16_t{0});
}

// What a hit costs

int Enemy::damage_of(const Blow& blow) {
    constexpr int throws_well = 8;  // a character
    const ThingState& by = blow.by;
    const ThingState* const thrower = around_.find(by.owner);
    const int own = by.kind == ThingState::Kind::player ? by.power : thrower != nullptr && thrower->kind == ThingState::Kind::player ? thrower->power : 0;
    const int all = own + blow.power();
    const bool is_strong = (place().flags & ThingPlace::much_stronger) != 0 ||
                           (place().kind >= static_cast<int>(PlacedKind::first_boss) && place().kind <= static_cast<int>(PlacedKind::last_boss));
    int damage = all;
    if (reaction() == Reaction::held && !blow.does(strikes::of_grip) && is_strong)
        damage = (around_.player().character == throws_well ? all : all >> 1) - 10;
    else if (it().more().stands_firm && !is(PlacedKind::demon))
        damage = all - 10;
    damage = std::max<int>(in_16_bits(damage - it().defence), 1);
    return vary_damage(damage);
}

void Enemy::take_health(ThingState& other) {
    constexpr int remembers_whom_he_hits = 13;  // a character
    const Blow blow(other);
    if (other.kind == ThingState::Kind::grip && blow.does(strikes::flings_at_others)) it().more().hits_others_in_flight = true;
    if (other.kind == ThingState::Kind::player && static_cast<PlayerState&>(other).character == remembers_whom_he_hits) other.target = around_.name_of(it());
    const int health_before = it().health;
    const int damage = damage_of(blow);
    it().health = in_16_bits(it().health - damage);

    const Body::Pair where = other.kind == ThingState::Kind::grip ? it().place : meeting_point(other);
    const bool is_one_of_many = blow.does(strikes::many);
    around_.show_hit(it(), {in_16_bits((it().place.x - where.x) >> 8), in_16_bits((where.y - it().place.y) >> 8)}, damage, is_one_of_many);
    if (!is_one_of_many && !around_.level().flags.flies && chance(8) == 0) spark(around_, it(), where);
    it().shake_time = 8;
    it().hits_time = 23;
    if (it().health <= 0) it().more().stands_firm = false;
    if (blow.does(strikes::shakes_level)) around_.shake(3);
    if (health_before >= 0 && it().health <= 0)
        be_beaten(blow, where);
    else
        only_hurt(blow, where);
    count_for_player(blow, health_before);
}

void Enemy::be_beaten(const Blow& blow, Body::Pair where) {
    const bool is_one_of_many = blow.does(strikes::many);
    const bool in_small_fry = around_.level().mode.small_fry;
    PlayerState& who = player();
    it().health = -1;
    it().more().drops_weapon = true;
    around_.play(206);
    if (in_small_fry) ++who.points;
    if (it().more().is_machine) {
        if (!is_one_of_many) flash_at(around_, &it(), where, {72, 1});
        around_.play(explodes);
        if (!is_one_of_many && !around_.level().flags.flies) debris(around_, it(), {}, Debris::Kind::any_of_two, Debris::Start::flies_up);
    } else {
        flash_at(around_, &it(), where, {72, 0});
    }
    if (it().more().is_boss) {
        around_.shake(4);
        around_.stop_then_slow();
    }
    drop_something();
    if (in_small_fry || (blow.by.kind != ThingState::Kind::player && blow.by.owner == ThingName::nobody)) return;
    constexpr int not_an_enemy = 100;
    const bool is_enemy = place().kind < not_an_enemy;
    if (place().kind < static_cast<int>(PlacedKind::first_boss)) count_beaten(it(), place(), around_);
    const int points = is_enemy ? around_.data().points(place().kind) : 100;
    who.points += points;
    around_.show_won(it(), {0, 0}, is_enemy ? points : 10, false);
}

void Enemy::only_hurt(const Blow& blow, Body::Pair where) {
    around_.play(chance(2) != 0 ? 204 : 205);
    flash_at(around_, &it(), where, {69, 0});
    if (!blow.does(strikes::many) && !around_.level().flags.flies && chance(4) == 0 && it().more().is_machine)
        debris(around_, it(), {}, Debris::Kind::any_of_two, Debris::Start::flies_up);
}

void Enemy::count_for_player(const Blow& blow, int health_before) {
    PlayerState& who = player();
    if (blow.by.kind != ThingState::Kind::player && blow.by.owner == ThingName::nobody) return;
    if (!blow.does(strikes::of_grip) && (&blow.by == &who || blow.by.owner == around_.name_of(who))) {
        const int all = who.cells * PlayerState::cell;
        const int more = health_before > 0 && it().health <= 0 ? 18 : it().hits / 2 + 2;
        const bool has_room = who.energy + more <= all;
        who.add_energy(more);
        if (has_room) around_.shine_energy();
    }
    constexpr int most = 255;
    if (it().hits < most) ++it().hits;
    if (!around_.level().mode.small_fry) who.points += in_16_bits(it().hits * it().hits);
    around_.count_hits(it());
}

// What it leaves behind

void Enemy::drop(PlacedKind kind, int variant) {
    constexpr int above = 8 * parts_of_pixel;
    around_.place({.kind = static_cast<int>(kind), .variant = variant, .x = it().place.x >> 8, .y = (it().place.y - above) >> 8});
}

void Enemy::drop_something() {
    if ((place().flags & ThingPlace::much_stronger) != 0 && place().kind < static_cast<int>(PlacedKind::first_boss)) return drop_energy();
    switch (static_cast<PlacedKind>(place().kind)) {
        case PlacedKind::bandit:
        case PlacedKind::bandit_2:
        case PlacedKind::wolf:
        case PlacedKind::robot:
        case PlacedKind::drone:
        case PlacedKind::unused_9:
        case PlacedKind::imp:
        case PlacedKind::bat: return drop_by_chance();
        case PlacedKind::soldier:
        case PlacedKind::soldier_2:
        case PlacedKind::air_car: return it().more().own_30 ? drop_energy() : drop_by_chance();
        case PlacedKind::demon: return it().level == 0 ? drop_by_chance() : drop_energy();
        case PlacedKind::metal_man: return drop_energy();
        default:
            if (place().kind >= static_cast<int>(PlacedKind::first_boss)) return;
            return it().variant > 2 ? drop_energy() : drop_by_chance();
    }
}

void Enemy::drop_by_chance() {
    constexpr int hidden_character = 19;
    const LevelState::Mode& mode = around_.level().mode;
    if (mode.small_fry && (around_.save().progress.items_stored >> hidden_character & 1) == 0 && chance(256) == 0) return drop(PlacedKind::collected, hidden_character);
    const bool needs_it = player().health < player().most_health >> 1;
    if (needs_it ? chance(2) != 0 || chance(4) == 0 : chance(4) != 0 || chance(2) != 0) return;
    if (chance(16) != 0 || mode.small_fry || mode.boss_parade) return drop(PlacedKind::energy_1);
    drop_better_one();
}

void Enemy::drop_energy() {
    const LevelState::Mode& mode = around_.level().mode;
    if (chance(8) == 0 && (place().flags & ThingPlace::much_stronger) == 0) return;
    if (chance(8) != 0 || mode.small_fry || mode.boss_parade) return drop(PlacedKind::energy_1);
    drop_better_one();
}

void Enemy::drop_better_one() {
    if (chance(2) != 0) return drop(PlacedKind::energy_2);
    if (chance(2) == 0) return drop(PlacedKind::life);
    drop((player().abilities & PlayerState::can_send_waves) != 0 ? PlacedKind::charge : PlacedKind::energy_2);
}

}  // namespace game
