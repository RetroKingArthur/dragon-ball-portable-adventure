#include "Game/Player/Moves/PlayerMove.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/Shots.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

void change(bool& flag, MovePlan::Keeps how, bool on_cloud) {
    if (how == MovePlan::Keeps::begins) flag = true;
    if (how == MovePlan::Keeps::ends || (how == MovePlan::Keeps::unless_on_cloud && !on_cloud)) flag = false;
}

}  // namespace

PlayerMove::PlayerMove(PlayerMoves& all, const MovePlan& plan) : all_(all), player_(all.player()), plan_(plan) {}

PlayerState& PlayerMove::me() { return player_.it(); }
Surroundings& PlayerMove::around() { return player_.around(); }
PlayerPowers& PlayerMove::powers() { return all_.powers(); }
void PlayerMove::begin_other(const char* move) { all_.begin(move); }
void PlayerMove::look(int action) { me().action = in_16_bits(action); }

void PlayerMove::begin() {
    PlayerState& it = me();
    player_.take_up(Player::Doing{Act::own, number_}, plan_.look);
    if (plan_.animation == MovePlan::Animation::again || plan_.animation == MovePlan::Animation::from_start) it.sprite.begin_again();
    if (plan_.animation == MovePlan::Animation::age || plan_.animation == MovePlan::Animation::from_start) it.age = 0;
    if (plan_.turns) player_.turn_by_buttons();
    if (plan_.usual_gravity || plan_.gravity) it.gravity = in_16_bits(plan_.gravity.value_or(player_.sheet().speeds.gravity));
    if (plan_.usual_gravity || plan_.gravity || plan_.fastest_fall) it.fastest_fall = in_16_bits(plan_.fastest_fall.value_or(player_.sheet().speeds.fall));
    if (plan_.shows) {
        it.flags.hidden = false;
        player_.be_touchable();
    }
    if (plan_.is_safe) player_.be_safe();
    if (plan_.notes_air && it.flags.falls) it.count = 1;
    const bool ran = it.flags.dashes;
    const bool on_cloud = it.more().rides_cloud;
    const bool in_air = plan_.counts == MovePlan::Counts::in_air || (plan_.counts == MovePlan::Counts::by_place && it.flags.falls);
    const int before = in_air ? it.blows_in_air : it.blows_on_ground;
    bool dashes = it.flags.dashes, falls = it.flags.falls, floats = it.flags.never_falls;
    change(dashes, plan_.dash, on_cloud);
    change(falls, plan_.falls, on_cloud);
    change(floats, plan_.floats, on_cloud);
    it.flags.dashes = dashes;
    it.flags.falls = falls;
    it.flags.never_falls = floats;
    if (plan_.ends_box) it.sprite.boxes[box].kind = -1;

    constexpr int slowest = -0x120, slowest_of_heavy_ones = -0x90;
    switch (plan_.rise) {
        case MovePlan::Rise::goes_on: break;
        case MovePlan::Rise::halved: it.speed.y = in_16_bits(it.speed.y <= slowest ? slowest : it.speed.y >> 1); break;
        case MovePlan::Rise::halved_less: it.speed.y = in_16_bits(it.speed.y <= slowest_of_heavy_ones ? slowest_of_heavy_ones : it.speed.y >> 1); break;
        case MovePlan::Rise::limited_and_stands: it.speed.x = 0; [[fallthrough]];
        case MovePlan::Rise::limited: it.speed.y = in_16_bits(std::max<int>(it.speed.y, slowest)); break;
        case MovePlan::Rise::set:
            if (plan_.speed_x) it.speed.x = in_16_bits(it.ahead(*plan_.speed_x));
            if (plan_.speed_y) it.speed.y = in_16_bits(*plan_.speed_y);
            break;
    }
    if (std::abs(it.speed.x) < plan_.least_speed) it.speed.x = in_16_bits(it.ahead(plan_.least_speed));
    if (plan_.strike) set_strike(before, ran);
    if (plan_.sends) it.more().sends = true;
    if (plan_.takes_charge) it.charged_cells = static_cast<std::int8_t>(player_.take_charge());
    if (plan_.costs != 0) player_.pay(plan_.costs);
    it.sprite.speed = static_cast<std::uint8_t>(plan_.paces[before != 0 && plan_.paces[2] != plan_.paces[0] ? 2 : ran ? 1 : 0]);
    if (!plan_.sounds.empty())
        if (const int sound = plan_.sounds[std::min(static_cast<std::size_t>(before), plan_.sounds.size() - 1)]; sound != 0) player_.play(sound);
    if (plan_.cries.one_time_in != 0) {
        if (!plan_.cries.special)
            player_.maybe_cry(plan_.cries.one_time_in, plan_.cries.who);
        else if (player_.sheet().voices.cries >= plan_.cries.who && (plan_.cries.one_time_in == 1 || player_.random(plan_.cries.one_time_in) == 0))
            player_.play(player_.sheet().voices.special);
    }
    const bool everywhere = plan_.counts == MovePlan::Counts::everywhere;
    if (in_air || everywhere || (plan_.counts == MovePlan::Counts::once_in_air && it.blows_in_air == 0)) ++it.blows_in_air;
    if (plan_.counts == MovePlan::Counts::on_ground || everywhere || (plan_.counts == MovePlan::Counts::by_place && !in_air)) ++it.blows_on_ground;
    if (plan_.flash != 0) flash(around(), &it, {static_cast<std::uint16_t>(plan_.flash), 0});
}

void PlayerMove::set_strike(int blows_before, bool ran) {
    const MovePlan::Strike& strike = *plan_.strike;
    strike.by_setting ? player_.hit_with(strike.number) : player_.hit_plainly_with(strike.number);
    PlayerState& it = me();
    const auto apply = [&](const MovePlan::Changes& changes) {
        if ((changes.runs && *changes.runs != ran) || blows_before < changes.from_blow) return;
        int power = changes.half ? it.extra_power[box] >> 1 : it.extra_power[box];
        power = changes.power_is.value_or(power + changes.power);
        it.extra_power[box] = in_16_bits(power);
        if (changes.half_push) it.push_x[box] = in_16_bits(it.push_x[box] >> 1);
        it.push_x[box] = in_16_bits(changes.push_x_is.value_or(it.push_x[box]) + changes.push_x);
        it.push_y[box] = in_16_bits(changes.push_y_is.value_or(it.push_y[box]) + changes.push_y);
        it.does[box] = (it.does[box] | changes.adds) & ~changes.without;
    };
    apply(strike.changes);
    for (const MovePlan::Changes& changes : strike.then) apply(changes);
}

void PlayerMove::strike_with(int number, bool with_half) {
    player_.hit_plainly_with(number);
    if (with_half) me().extra_power[box] = in_16_bits(me().extra_power[box] >> 1);
}

void PlayerMove::push_with(int x, int y) {
    me().push_x[box] = in_16_bits(x);
    me().push_y[box] = in_16_bits(y);
}

int PlayerMove::number_in_plan(const char* name, int otherwise) const {
    const engine::Json* const found = plan_.more.find(name);
    return found == nullptr || found->empty() ? otherwise : found->whole();
}

int PlayerMove::element_in_plan(const char* name, std::size_t at) const {
    const engine::Json* const found = plan_.more.find(name);
    return found == nullptr || found->empty() || at >= found->list().size() ? 0 : found->list()[at].whole();
}

bool PlayerMove::strikes_now() { return me().sprite.boxes[box].kind != -1; }

bool PlayerMove::lands(Lands how) {
    PlayerState& it = me();
    if (!it.contact.ground) {
        it.count = 1;
        return false;
    }
    if (it.count == 0) return false;
    if (how == Lands::softly) {
        player_.touch_down();
    } else {
        player_.dust_at_feet();
        it.speed.y = 0;
        player_.land_heavily();
    }
    it.count = 0;
    return true;
}

void PlayerMove::stay_on_ground() {
    if (me().contact.ground) me().speed.y = 0;
}

bool PlayerMove::goes_on_with(std::initializer_list<Next> moves) {
    return std::ranges::any_of(moves, [&](Next next) { return next == Next::strike ? player_.strikes() : next == Next::jump ? player_.jumps() : player_.lets_wave_go(); });
}

bool PlayerMove::goes_on_with(const std::vector<Next>& moves) {
    return std::ranges::any_of(moves, [&](Next next) { return goes_on_with({next}); });
}

void PlayerMove::shock(std::int16_t& done, const MovePlan::Shock& how) {
    if (done != 0) return;
    around().stop(how.stop);
    done = 1;
    if (how.shake != 0) player_.shake(how.shake);
}

bool PlayerMove::slides_fast(int faster_than) {
    constexpr engine::AnimationName smoke{69, 2};
    PlayerState& it = me();
    if (std::abs(it.speed.x) <= faster_than) return false;
    ++it.steps_in_act;
    const bool puffs = (it.steps_in_act & 7) == 0;
    if (puffs) player_.puff({it.left - 8, it.bottom}, smoke, {0, 0x70}, {0, -0x11});
    if ((it.steps_in_act & 15) == 0) player_.dust(it.left - 8, it.bottom);
    return puffs;
}

void PlayerMove::shoot(Body::Pair from, Body::Pair speed, Body::Pair acceleration, int strike) {
    around().make(std::make_unique<Bullet>(around(), me(), Bullet::Plan{.from = from, .speed = speed, .acceleration = acceleration, .strike = strike}));
}

void PlayerMove::spray(Body::Pair from, int strike) {
    const int speed = player_.random(256) | 0x500;
    const int angle = player_.random(32) - 15;
    const int across = engine::sine(angle + engine::full_turn / 4), down = engine::sine(angle);
    shoot(from, {speed * across >> 14, speed * down >> 14}, {across >> 9, down >> 9}, strike);
}

ThingState* PlayerMove::send_missile(Body::Pair from, int speed, int acceleration, int waits, int turn, int steps, int strike) {
    return around().make(std::make_unique<Missile>(around(), me(), Missile::Plan{.from = from, .speed = speed, .acceleration = acceleration, .waits = waits, .turn = turn, .steps = steps, .strike = strike}));
}

void PlayerMove::send_rocket(Body::Pair from, int speed, int acceleration, int strike) {
    around().make(std::make_unique<Rocket>(around(), me(), Rocket::Plan{.from = from, .speed = {speed, 0}, .acceleration = {acceleration, 0}, .strike = strike}));
}

void PlayerMove::keep(const ThingState* thing) {
    if (thing != nullptr) me().owner = around().name_of(*thing);
}

bool PlainBlow::push() {
    PlayerState& it = me();
    bool only = false;
    for (const MovePlan::Push& push : plan().pushes) {
        if (it.age < push.from || it.age > push.to || (push.runs && *push.runs != it.flags.dashes) || it.blows_on_ground < push.from_blow) continue;
        it.speed.x = in_16_bits(it.ahead(push.speed));
        only |= push.only;
    }
    return only;
}

bool PlainBlow::look_is_over() {
    if (!me().flags.ended) return false;
    if (action() + 1 >= plan().look + plan().looks) {
        stand();
        return true;
    }
    look(action() + 1);
    return false;
}

void PlainBlow::step() {
    PlayerState& it = me();
    const MovePlan& how = plan();
    const bool only_pushed = push();
    if (how.dash_ends && !player_.held(key::sideways)) it.flags.dashes = false;
    if (!only_pushed && it.age >= how.brakes_from) how.brakes_fast ? player_.slow_down_fast() : player_.slow_down();
    if (how.in_air && it.contact.ground) {
        player_.touch_down();
        return stand();
    }
    if (look_is_over()) return;
    if (how.shock.first && it.flags.has_struck) shock(it.count, how.shock);
    if ((how.waits_for_box || how.notes_box) && strikes_now()) it.timer = 1;
    player_.charge();
    if (how.waits_for_box ? it.timer == 0 : !it.flags.has_struck) return;
    if (how.shock.stop != 0 && !how.shock.first) shock(it.timer, how.shock);
    for (const Next next : how.next) {
        if (next == Next::strike && (player_.can(static_cast<PlayerSheet::Ability>(how.no_strike_with)) || (how.strikes_first_only && it.blows_on_ground != 0))) continue;
        if (goes_on_with({next})) return;
    }
}

}  // namespace game
