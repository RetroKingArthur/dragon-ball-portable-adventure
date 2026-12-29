#include "Game/Player/Acts/Pains.hpp"

#include "Game/Things/PlacedState.hpp"
#include "Game/Things/Blow.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

enum Look : std::int16_t {
    is_hurt = 61,
    is_hurt_too = 62,
    is_flung = 63,
    comes_down_again = 64,
    touches = 65,
    lies_there = 66,
    hits_wall = 67,
    stands_up = 68,
    hits_floor = 69,
    is_burnt = 70,
    is_frozen = 71,
    is_dizzy = 72,
    is_stunned = 73,
};
constexpr int most_stun = 0x400;

}  // namespace

void PlayerPains::begin(Act act) {
    switch (act) {
        case Act::thrown: return begin_flight();
        case Act::burn: return begin_burning();
        case Act::freeze: return begin_freezing();
        case Act::dizzy: return begin_dizziness();
        case Act::stunned: return begin_doom();
        default: return;
    }
}

void PlayerPains::step(Act act) {
    switch (act) {
        case Act::hurt: return reel();
        case Act::thrown: return fly();
        case Act::burn: return burn();
        case Act::freeze: return freeze();
        case Act::dizzy: return stagger();
        case Act::stunned: return wait_for_doom();
        case Act::held: return be_held();
        default: return;
    }
}

// Somebody hits him

void PlayerPains::be_hit_by(ThingState& other) {
    constexpr int guards_well = 15, shakes = 8;
    const Blow blow(other);
    PlayerState& it = me();
    it.more().is_busy = false;
    it.flags.hidden = false;
    player_.be_touchable();
    it.shake_x = it.shake_y = 0;
    const bool guards = player_.does(Act::guard);
    if (blow.does(strikes::makes_dizzy)) {
        if (it.flags.looks_left != other.flags.looks_left) player_.start(Act::dizzy);
        return;
    }
    if (blow.does(strikes::dooms)) {
        player_.around().ray_has_hit(other, it);
        // Goku is only hurt
        if (it.character != 0) return guards && it.timer > guards_well ? player_.flash("player-3") : player_.start(Act::stunned);
    }
    take_health(other);
    if (blow.does(strikes::does_nothing)) {
        it.more().is_hit_again = false;
        return;
    }
    if (guards) {
        it.more().is_hit_again = false;
        it.flags.guards = true;
        it.shake_time = shakes;
        return;
    }
    if (it.health <= 0) it.more().sends = false;
    if (blow.does(strikes::burns | strikes::freezes) && it.owner == ThingName::nobody && it.target == ThingName::nobody) it.more().sends = false;
    if (!it.more().sends) look_away_from(other);
    it.flags.dashes = it.flags.is_still = false;
    it.flags.guards = true;
    // Who sends a wave stays where he is
    if (it.more().sends) return add_stun(blow);
    if (be_pushed_by(blow)) return;
    it.more().is_hit_again = false;
    player_.take_up(Act::hurt, is_hurt);
    it.sprite.begin_again();
    if (player_.sheet().reels_by_place ? !it.contact.ground : player_.random(2) != 0) it.action = is_hurt_too;
}

void PlayerPains::look_away_from(const ThingState& other) { me().flags.looks_left = !other.flags.looks_left; }

bool PlayerPains::be_pushed_by(const Blow& blow) {
    constexpr int usual = -0x120, far = -0x200, flings = 255;
    PlayerState& it = me();
    const bool is_flying = player_.does(Act::thrown);
    it.set_speed(-blow.by.push_x[blow.box], blow.by.push_y[blow.box]);
    if (it.speed.y > it.fastest_fall) {
        it.fastest_fall = it.speed.y;
        it.more().falls_faster = true;
    }
    if (it.speed.x == 0 && it.speed.y == 0) it.speed.x = usual;
    it.speed.x = in_16_bits(it.ahead(it.speed.x));
    if (blow.does(strikes::hard)) {
        it.stun = most_stun;
        player_.start(Act::thrown);
        return true;
    }
    add_stun(blow);
    if (it.health > 0 && blow.does(strikes::burns | strikes::freezes)) {
        it.more().is_hit_again = false;
        player_.start(blow.does(strikes::burns) ? Act::burn : Act::freeze);
        return true;
    }
    if (it.stun > flings) {
        it.speed.x = in_16_bits(it.ahead(far));
        if (it.speed.y == 0) it.speed.y = far;
    } else if (!is_flying) {
        return false;
    }
    if (is_flying) it.speed.y = std::max(it.speed.y, in_16_bits(0));
    player_.start(Act::thrown);
    return true;
}

void PlayerPains::add_stun(const Blow& blow) {
    constexpr int always = 28, most_at_once = 400;
    me().stun = in_16_bits(std::min(me().stun + std::min(blow.power() + always, most_at_once), most_stun));
}

int PlayerPains::damage_of(const Blow& blow) {
    PlayerState& it = me();
    const bool guards = player_.does(Act::guard);
    if (guards && !blow.does(strikes::of_grip)) return 1 + player_.random(4);
    const PlayerFlags& more = it.more();
    const bool is_weak = it.flags.dashes || more.charges || (more.sends && !more.is_never_weak);
    const int damage = player_.damage_by_chance(std::max<int>(in_16_bits(blow.by.power + blow.power() - (is_weak ? it.defence >> 1 : it.defence)), 1));
    return guards ? in_16_bits(damage) >> 1 : damage;
}

void PlayerPains::take_health(ThingState& other) {
    constexpr int guard_begins = 16, lies_long = 255;
    constexpr engine::AnimationName guarded{79, 0}, struck{69, 0};
    PlayerState& it = me();
    const bool guards = player_.does(Act::guard);
    const bool is_grip = other.kind == ThingState::Kind::grip;
    const Body::Pair where = is_grip ? it.place : player_.place_of_hit(other);
    ThingState* const holder = is_grip ? player_.around().find(other.owner) : nullptr;
    const Blow blow = holder != nullptr ? Blow(*holder, ThingState::strike_box) : Blow(other);
    if (blow.does(strikes::hides)) it.flags.hidden = !it.flags.hidden;
    if (blow.does(strikes::flashes)) player_.around().flash("hit");
    if (blow.does(strikes::turns_round)) it.flags.looks_left = !it.flags.looks_left;
    if (blow.does(strikes::does_nothing)) return;
    if (blow.does(strikes::can_hit_again)) it.more().is_hit_again = true;
    player_.show_flash(where, guards ? guarded : struck);
    if (!guards) shake_machine();

    const bool counts = player_.energy_counts();
    int damage = damage_of(blow);
    if (!counts) damage = 0;
    if (guards && it.timer <= guard_begins) {
        damage = 0;
        player_.flash("player-3");
    }
    if (counts) player_.around().show_hit(it, {in_16_bits((it.place.x - where.x) >> 8), in_16_bits((where.y - it.place.y) >> 8)}, in_16_bits(damage), false);
    spark(player_.around(), it, where);

    it.health = in_16_bits(it.health - in_16_bits(damage));
    if (player_.does(Act::pose)) it.health = std::max(it.health, in_16_bits(1));
    it.health = std::max(it.health, in_16_bits(0));
    const int more_energy = guards ? 1 : 8;
    const bool has_room = it.energy + more_energy <= it.cells * PlayerState::cell;
    it.add_energy(more_energy);
    if (has_room) player_.around().shine_energy();
    player_.shake(2);
    if (guards) {
        it.health = std::max(it.health, in_16_bits(1));
        return;
    }
    cry(blow);
    if (it.health > 0) return;
    it.flags.no_hits = true;
    it.stun = lies_long;
}

void PlayerPains::cry(const Blow& blow) {
    constexpr int burns = 209, freezes = 210, hurts = 204;
    player_.play(blow.does(strikes::burns) ? burns : blow.does(strikes::freezes) ? freezes : hurts);
    const std::vector<int>& cries = player_.sheet().voices.pain;
    if (cries.empty() || player_.random(4) != 0) return;
    player_.play(cries.size() == 1 || player_.random(2) != 0 ? cries.front() : cries.back());
}

void PlayerPains::reel() {
    constexpr int stands_firm = 4, lasts = 20, brake = 32;
    PlayerState& it = me();
    if (player_.sheet().is_hero && player_.energy_counts() && can(PlayerSheet::has_special) && player_.pressed(key::guard) && it.energy >= PlayerState::cell) {
        it.shake_x = 0;
        it.flags.guards = false;
        return player_.begin_special();
    }
    if (it.contact.ground) it.speed.y = 0;
    if (it.timer > stands_firm) player_.slow_down(brake);
    if (++it.timer <= lasts) return;
    it.shake_x = 0;
    it.flags.guards = false;
    player_.start(Act::stand);
}

}  // namespace game
