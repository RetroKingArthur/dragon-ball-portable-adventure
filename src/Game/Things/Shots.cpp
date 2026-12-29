#include "Game/Things/Shots.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/PlacedThing.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

constexpr int in_front = 9;  // of most things
constexpr int walker_robot = 9;  // characters
constexpr int metal_man = 10;
constexpr int soldier = 25;
constexpr int battle_jacket = 27;
constexpr int sent_back = 212;  // sounds
constexpr int flies_off = 401;
constexpr engine::AnimationName goes_out{71, 1};


int part(int speed, int angle) { return speed * engine::sine_wave()[static_cast<std::size_t>(angle)] >> 14; }
constexpr int quarter = engine::full_turn / 4;

}  // namespace

void Shot::put_before(Body::Pair from) {
    me().place.x += me().ahead(from.x * parts_of_pixel);
    me().place.y += from.y * parts_of_pixel;
}

void Shot::only_meets_strikes() { me().nothing_from[ThingState::body_box] = (me().nothing_from[ThingState::body_box] & ~7u) | 3; }

void Shot::take_next_place(const Places& places, engine::AnimationName animation) {
    std::int8_t& next = maker()->shots;
    const auto place = ThingSprite::first_tile + places.first + static_cast<std::uint32_t>(next * places.size);
    if (++next >= places.count) next = 0;
    constexpr int colours = 2;
    me().sprite.set_up(place, in_front, animation, colours, {.priority = 2});
}

std::uint32_t Shot::strike_of(const ThingState& other) { return other.does[other.flags.uses_strike ? ThingState::strike_box : ThingState::body_box]; }

void Shot::turn_against_others() {
    me().flags.can_be_struck = false;
    me().flags.strikes = true;
}

void Shot::belongs_to(ThingState& other) {
    around_.play(sent_back);
    std::int16_t& power = me().extra_power[ThingState::strike_box];
    power = static_cast<std::int16_t>(power + (power >> 1));
    const ThingState* const sender = owner();
    if (sender != nullptr && sender->kind == ThingState::Kind::placed && around_.is_usual_enemy(static_cast<const PlacedState&>(*sender))) power = static_cast<std::int16_t>(power * 2);
    me().owner = around_.name_of(other);
}

void Shot::burst() {
    flash(around_, &me(), {72, 2});
    me().flags.gone = me().flags.no_hits = true;
    around_.play(504);
}

bool Bullet::enter() {
    begin_as_shot();
    give_picture(ThingPictures::tiles_always_there, {71, 0}, InOrder{in_front});
    me().sprite.flags.priority = 1;
    put_before(plan_.from);
    only_meets_strikes();
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().set_acceleration(me().ahead(plan_.acceleration.x), plan_.acceleration.y);
    if (is_from_player()) {
        const bool goes_through_walls = around_.player().character == battle_jacket;
        if (goes_through_walls) me().timer = 1;
        strike(plan_.strike, ThingState::strike_box, Power::own);
        me().does[ThingState::strike_box] |= strikes::is_shot;
        me().extra_power[ThingState::strike_box] >>= 1;
    } else {
        strike(plan_.strike);
    }
    if (me().speed.y == 0 && me().acceleration.y == 0) me().place.y += (2 - chance(4)) * parts_of_pixel;
    me().flags.goes_through = me().flags.never_falls = me().flags.repeats = true;
    around_.play(503);
    return true;
}

void Bullet::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    const std::uint32_t does = strike_of(other);
    if ((does & strikes::sends_bullets_back) != 0)
        fly_back(other);
    else if ((does & strikes::is_shot) == 0)
        go_out();
}

void Bullet::fly_back(ThingState& other) {
    around_.play(sent_back);
    me().owner = around_.name_of(other);
    me().flags.looks_left = !me().flags.looks_left;
    turn_against_others();
    const int speed = static_cast<std::int16_t>(me().speed.x * 2);
    const int angle = (32 - chance(64)) & (engine::full_turn - 1);
    me().set_speed(-part(speed, angle + quarter), part(speed, angle));
    ++me().sprite.palette;
}

void Bullet::go_out() {
    me().flags.no_hits = true;
    me().flags.repeats = me().flags.ended = false;
    begin_animation(goes_out);
    me().set_speed(0, 0);
}

void Bullet::behave() {
    ThingState::Flags& flags = me().flags;
    if (me().sprite.variant == goes_out.variant) {
        flags.no_hits = true;
        if (flags.ended) flags.gone = true;
        return;
    }
    if (me().timer == 0 && me().contact.any()) {
        go_out();
        flags.has_struck = false;
        me().sprite.palette = 4;
    }
    if (!flags.has_struck) return;
    flags.no_hits = true;
    me().vanish();
}

Missile::Missile(Surroundings& around, ThingState& shooter, const Plan& plan) : Shot(around, shooter), plan_(plan), speed_(static_cast<std::int16_t>(plan.speed)) {
    constexpr int usual_steps = 512;
    if (plan_.steps == 0) plan_.steps = usual_steps;
}

bool Missile::enter() {
    begin_as_shot();
    if (is_from_player()) {
        strike(plan_.strike, ThingState::strike_box, Power::own);
        look_like_players();
    } else {
        give_look();
        strike(plan_.strike);
    }
    put_before(plan_.from);
    only_meets_strikes();
    around_.play(flies_off);
    me().flags.looks_left = false;
    me().flags.never_falls = me().flags.repeats = true;
    around_.play(flies_off);
    find_somebody();
    return true;
}

void Missile::look_like_players() {
    constexpr Places of_battle_jacket{0x920, 0x100, 13};
    constexpr Places of_metal_man{0x1340, 0x100, 3};
    constexpr Places of_others{0x9a0, 0x320, 4};
    constexpr int more_power = 15;
    character_ = around_.player().character;
    if (character_ != battle_jacket && character_ != metal_man) return take_next_place(of_others, {126, 0});
    me().extra_power[ThingState::strike_box] += more_power;
    take_next_place(character_ == battle_jacket ? of_battle_jacket : of_metal_man, {138, 0});
}

void Missile::give_look() {
    constexpr int small = 9;  // tiles
    constexpr int large = 25;
    const auto is_one_of = [&](auto... numbers) { return ((plan_.strike == numbers) || ...); };
    if (is_one_of(99, 112)) {
        give_picture(small, {138, 0});
    } else if (is_one_of(52, 53, 96)) {
        give_picture(large, {126, 0});
    } else {
        give_picture(small, {126, 0});
        me().sprite.animation = 115;
    }
}

void Missile::find_somebody() {
    constexpr int from_above = 112;
    me().target = is_from_player() ? around_.nearest_enemy() : static_cast<const PlacedState*>(maker())->opponent;
    const Body::Pair way = plan_.strike == from_above ? Body::Pair{15 - chance(32), -120} : Body::Pair{maker()->side(), 0};
    go(engine::direction(static_cast<std::int16_t>(way.x), static_cast<std::int16_t>(way.y)) >> 6);
}

void Missile::go(int angle) {
    me().timer = static_cast<std::int16_t>(angle);
    me().sprite.variant = static_cast<std::uint8_t>(((angle + 64) & (engine::full_turn - 1)) >> 7);
    me().set_speed(part(speed_, angle + quarter), part(speed_, angle));
}

int Missile::angle_to(const ThingState& goal) {
    const auto pixels = [](int distance) { return static_cast<std::int16_t>(distance >> 8); };
    const int angle = engine::direction(pixels(goal.place.x - me().place.x), pixels(goal.place.y - me().place.y)) >> 6;
    const int away = std::abs(angle - me().timer);
    if (away < plan_.turn || away > engine::full_turn - plan_.turn) return angle;
    const bool is_to_the_right = ((angle - me().timer) & (engine::full_turn - 1)) < engine::full_turn / 2;
    return (me().timer + (is_to_the_right ? plan_.turn : -plan_.turn)) & (engine::full_turn - 1);
}

void Missile::behave() {
    if (character_ != 0 && around_.player().character != character_) return me().vanish();  // the pictures are gone
    me().flags.no_hits = false;
    if (plan_.steps != 0) {
        --plan_.steps;
        if (++me().count <= plan_.waits) {
            faster();
        } else {
            me().count = 0;
            if (const ThingState* const goal = around_.find(me().target); goal != nullptr) {
                const int angle = angle_to(*goal);
                faster();
                go(angle);
            }
        }
    }
    if (!me().flags.has_struck && !me().contact.any()) return;
    burst();
}

void Missile::hit_by(ThingState& other) {
    constexpr int at_least = 64;
    me().flags.has_struck = false;
    me().flags.no_hits = true;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        me().contact = {.ground = true};
        return;
    }
    turn_against_others();
    me().set_speed(-me().speed.x, -me().speed.y);
    me().timer = static_cast<std::int16_t>((me().timer + engine::full_turn / 2) & (engine::full_turn - 1));
    me().target = me().owner;
    plan_.steps = std::max(plan_.steps, at_least);
    plan_.turn = std::max(plan_.turn, at_least);
    belongs_to(other);
}

bool Rocket::enter() {
    begin_as_shot();
    if (is_from_player()) {
        strike(plan_.strike, ThingState::strike_box, Power::own);
        look_like_players();
    } else {
        give_look();
        strike(plan_.strike);
    }
    put_before(plan_.from);
    only_meets_strikes();
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().set_acceleration(me().ahead(plan_.acceleration.x), plan_.acceleration.y);
    me().flags.goes_through = me().flags.never_falls = me().flags.repeats = true;
    around_.play(flies_off);
    return true;
}

void Rocket::look_like_players() {
    constexpr int more_power = 80;
    const int character = around_.player().character;
    me().timer = static_cast<std::int16_t>(character);
    if (character != walker_robot) return take_next_place({0x9a0, 0x320, 4}, {126, 0});
    const std::int8_t next = maker()->shots;
    take_next_place({0xdc0, 0, 1}, {138, 9});
    maker()->shots = next;
    me().extra_power[ThingState::strike_box] += more_power;
}

void Rocket::give_look() {
    constexpr int of_great_robot = 100;
    if (plan_.strike != of_great_robot) {
        give_picture(25, {126, 0});
        return;
    }
    give_picture(9, {138, 8});
    me().sprite.variant = plan_.speed.y > 0 ? 11 : plan_.speed.x < 0 ? 10 : 9;
}

void Rocket::behave() {
    if (me().timer != 0 && around_.player().character != me().timer) return me().vanish();
    me().flags.no_hits = false;
    if (me().flags.has_struck || me().contact.any()) burst();
}

void Rocket::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    me().flags.no_hits = true;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        me().contact = {.ground = true};
        return;
    }
    me().flags.looks_left = !me().flags.looks_left;
    turn_against_others();
    me().set_speed(-me().speed.x, -me().speed.y);
    me().set_acceleration(-me().acceleration.x, -me().acceleration.y);
    belongs_to(other);
}

bool Grenade::enter() {
    constexpr int number = 76;
    constexpr engine::AnimationName look{81, 21};
    begin_as_shot();
    if (is_from_player()) {
        const std::int8_t next = maker()->shots;
        take_next_place({0x540, 0x120, 6}, look);
        maker()->shots = next > 5 ? std::int8_t{0} : next;
        strike(number, ThingState::strike_box, Power::own);
        me().does[ThingState::strike_box] |= strikes::does_nothing;
        me().charge = 1;
    } else {
        give_picture(9, look);
        strike(number);
    }
    put_before(from_);
    only_meets_strikes();
    fly_off();
    return true;
}

// The further the other one is, the further it flies. The player aims at nobody and always throws far.
void Grenade::fly_off() {
    constexpr int far = 0x6c00;
    const ThingState* const goal = is_from_player() ? nullptr : around_.find(static_cast<const PlacedState*>(maker())->opponent);
    const int distance = goal == nullptr ? far : std::abs(goal->place.x - me().place.x);
    me().flags.falls = me().flags.repeats = true;
    const Body::Pair speed = distance < 0x5800 ? Body::Pair{0x180, -0x280} : distance < far ? Body::Pair{0x200, -0x300} : Body::Pair{0x260, -0x3a0};
    me().set_speed(me().ahead(speed.x), speed.y);
}

void Grenade::behave() {
    ThingState::Flags& flags = me().flags;
    const bool is_players = me().charge != 0;
    if (is_players && flags.strikes && around_.player().character != soldier) return me().vanish();
    flags.no_hits = false;
    if (me().contact.any()) {
        if (me().timer != 0) {
            flags.guards = true;  // that ends it
        } else {
            me().speed.y = static_cast<std::int16_t>(-(me().speed.y >> 1));
            me().sprite.variant = 22;
            ++me().timer;
        }
    }
    if (!flags.guards && !flags.has_struck) return;
    if (!is_players) return burst();
    around_.make(std::make_unique<Explosion>(around_, me(), 140));
    flags.gone = flags.no_hits = true;
}

void Grenade::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        me().flags.guards = me().flags.goes_next = true;
        return;
    }
    me().flags.looks_left = !me().flags.looks_left;
    turn_against_others();
    me().set_speed(-me().speed.x, -me().speed.y);
    me().flags.no_hits = true;
    belongs_to(other);
}

bool Bomb::show_bomb(int variant) {
    const bool has_room = give_picture(4, {160, 0});  // for the colours
    me().sprite.show({95, static_cast<std::uint8_t>(variant)});
    return has_room;
}

bool Bomb::enter() {
    begin_as_shot();
    if (!show_bomb(12)) return false;
    me().gravity = 64;
    me().fastest_fall = 0x480;
    begin_to_fall();
    return true;
}

void Bomb::begin_to_fall() {
    does_ = Does::falls;
    me().flags.falls = me().flags.goes_through = true;
    me().does[ThingState::strike_box] = 0;
    me().nothing_from[ThingState::body_box] = 0;
    me().owner = ThingName::nobody;
}

void Bomb::behave() {
    if (does_ == Does::hangs) return hang();
    if (does_ == Does::falls) return fall();
    if (++me().timer > 8) me().flags.gone = true;
}

// Not on the ground that it began in
void Bomb::fall() {
    if (!me().contact.ground)
        me().timer = 1;
    else if (me().timer != 0)
        explode();
}

void Bomb::explode() {
    does_ = Does::explodes;
    me().flags.is_still = me().flags.goes_through = me().flags.hidden = true;
    flash(around_, &me(), {72, 2});
    around_.play(504);
    strike(31);
    me().timer = 0;
}

void Bomb::hit_by(ThingState& other) {
    if (does_ != Does::falls) return;
    me().flags.has_struck = false;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) return explode();
    me().flags.looks_left = other.flags.looks_left;
    turn_against_others();
    me().set_speed(me().ahead(0x200), -me().speed.y);
    belongs_to(other);
}

bool Explosion::enter() {
    constexpr int more_power = 30;
    constexpr int of_robot = 97;
    begin_as_shot();
    me().flags.is_still = me().flags.goes_through = me().flags.hidden = true;
    reach(10);
    game::flash(around_, &me(), {75, 0});
    around_.play(505);
    if (maker()->flags.strikes) {
        strike(strike_, ThingState::strike_box, Power::own);
        me().extra_power[ThingState::strike_box] += more_power;
        if (strike_ == of_robot) me().does[ThingState::strike_box] |= strikes::of_grip;
    } else {
        strike(strike_);
    }
    return true;
}

void Explosion::behave() {
    if (me().timer == 4) reach(30);
    // Time passes twice as fast for those that strike the enemies
    if (me().flags.strikes && ++me().timer > 12) me().flags.gone = true;
    if (++me().timer > 32) me().flags.gone = true;
}

}  // namespace game
