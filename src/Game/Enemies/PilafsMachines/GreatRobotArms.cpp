#include "Game/Enemies/PilafsMachines/GreatRobotArms.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"
#include "Game/Things/PlacedState.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace game {
namespace {

constexpr int body_pictures = 136;  // animations
constexpr int weapon_pictures = 137;
constexpr int broken_pictures = 168;
constexpr engine::AnimationName smoke{69, 2};
constexpr int lifts_weapon = 412;  // sounds
constexpr int bright = 3;  // a palette

}  // namespace

bool GreatRobotArms::enter() {
    constexpr ThingSprite::Flags how{.priority = 2, .keeps_colours = true};
    constexpr int tiles = 269;
    begin_as_shot();
    if (!give_picture(tiles, {body_pictures, 0}, Colours::own)) return false;
    // Behind each other in the picture memory
    constexpr std::array<std::uint32_t, 8> sizes{0x280, 0x140, 0x820, 0x8c0, 0x580, 0x280, 0x320, 0};
    std::uint32_t place = me().sprite.tiles;
    std::size_t next = 0;
    for (std::size_t i = 0; i < body_.size(); ++i) {
        const engine::AnimationName picture{body_pictures, static_cast<std::uint8_t>(i)};
        colours_[i] = i == 0 ? me().sprite.palette : around_.pictures().palette_for(picture, Colours::own);
        body_[i].set_up(place, 15, picture, colours_[i], how);
        place += sizes[next++];
    }
    for (Weapon& weapon : weapons_) {
        weapon.sprite.set_up(place, 14, {weapon_pictures, 0}, colours_[&weapon == &weapons_[hatch] ? 4 : 2], how);
        place += sizes[next++];
    }
    ThingState::Flags& flags = me().flags;
    flags.goes_through = flags.is_still = flags.never_falls = flags.stays_when_far = true;
    return true;
}

void GreatRobotArms::behave() {
    const ThingState* const robot = owner();
    if (robot == nullptr) {
        me().flags.gone = true;
        return;
    }
    if (is_broken_) {
        me().place = {robot->place.x - 0x800, robot->place.y + 0x3c00};
        return;
    }
    if (static_cast<const PlacedState*>(robot)->step == GreatRobot::is_broken) return begin_to_lie();
    go_with_robot();
    choose_colours();
    if (robot_.it().health <= 0 || robot_.reaction() == Enemy::Reaction::dizzy) return;
    use_arm(0);
    use_arm(1);
    switch (robot_.hatch_move_) {
        case GreatRobot::HatchMove::none: put_away(hatch); break;
        case GreatRobot::HatchMove::sends_rocket: send_rocket_from_hatch(); break;
        case GreatRobot::HatchMove::sends_missile: send_missiles_from_hatch(); break;
    }
    me().flags.repeats = true;
}

void GreatRobotArms::go_with_robot() {
    const ThingState& robot = *owner();
    me().place = robot.place;
    me().shake_x = robot.shake_x;
    me().shake_y = robot.shake_y;
    const int first = robot.speed.x != 0 ? 5 : 0;
    for (std::size_t i = 0; i < body_.size(); ++i) body_[i].variant = static_cast<std::uint8_t>(first + static_cast<int>(i));
}

void GreatRobotArms::choose_colours() {
    const bool is_bright = owner()->sprite.palette == bright;
    const auto palette = [&](std::size_t part) { return static_cast<std::uint8_t>(is_bright ? bright : colours_[part]); };
    for (std::size_t i = 0; i < body_.size(); ++i) body_[i].palette = palette(i);
    weapons_[0].sprite.palette = weapons_[1].sprite.palette = palette(2);
    weapons_[hatch].sprite.palette = palette(4);
}

void GreatRobotArms::use_arm(int arm) {
    switch (robot_.arm_moves_[static_cast<std::size_t>(arm)]) {
        case GreatRobot::ArmMove::none: return put_away(arm);
        case GreatRobot::ArmMove::throws: return throw_bombs(arm);
        case GreatRobot::ArmMove::sends_rocket: return send_rocket(arm);
        case GreatRobot::ArmMove::shoots: return shoot(arm);
    }
}

bool GreatRobotArms::begins(int weapon) {
    if (is_busy(me(), weapon)) return false;
    me().more_flags |= busy(weapon);
    return true;
}

void GreatRobotArms::go_to(int arm, Phase next) { weapons_[static_cast<std::size_t>(arm)].sprite.variant = static_cast<std::uint8_t>(arm * count_of_phases + next); }

// What all moves of an arm begin and end with. False: that is for the move itself.
bool GreatRobotArms::shared_phase(int arm, Phase first_of_move) {
    Weapon& weapon = weapons_[static_cast<std::size_t>(arm)];
    switch (phase(arm)) {
        case rises:
            if (weapon.ended) go_to(arm, is_ready);
            return true;
        case is_ready:
            if (!weapon.ended) return true;
            if (weapon.rest != 0) {
                if (--weapon.rest == 0) go_to(arm, sinks);
            } else if (--weapon.wait < 0) {
                go_to(arm, first_of_move);
            }
            return true;
        case sinks:
            if (!weapon.ended) return true;
            weapon.sprite.variant = 0;
            put_away(arm);
            return true;
        default: return false;
    }
}

void GreatRobotArms::throw_bombs(int arm) {
    Weapon& weapon = weapons_[static_cast<std::size_t>(arm)];
    if (begins(arm)) {
        weapon.wait = robot_.by_level(32, 12, 12, 12);
        weapon.times = robot_.by_level(18, 10, 10, 10);
        weapon.shots = weapon.rest = 0;
        go_to(arm, rises);
        around_.play(lifts_weapon);
    }
    if (shared_phase(arm, opens_to_throw) || !weapon.ended) return;
    switch (phase(arm)) {
        case opens_to_throw: return go_to(arm, throws);
        case throws: {
            if (--weapon.times != 0) return;
            go_to(arm, recoils);
            constexpr int fast = 160;
            const PlacedState& robot = robot_.it();
            const int before = arm == 0 ? robot.ahead(-0x2800) : 0;
            const int distance = std::abs(robot.place.x - (robot_.opponent().place.x + before)) >> 6;
            const int speed = in_16_bits(distance + 127 - chance(256));
            const int up = -chance(256);
            if (arm == 0) throw_speed_ = speed;  // the second one flies less far
            around_.make(std::make_unique<RoundBomb>(around_, robot_.it(), RoundBomb::Plan{.from = muzzle(arm, -6), .speed = {throw_speed_ < fast ? throw_speed_ : throw_speed_ - 64, up}}));
            return;
        }
        case recoils:
            weapon.rest = robot_.by_level(32, 32, 32, 14);
            return go_to(arm, is_ready);
        default: return;
    }
}

void GreatRobotArms::send_rocket(int arm) {
    Weapon& weapon = weapons_[static_cast<std::size_t>(arm)];
    if (begins(arm)) {
        weapon.wait = robot_.by_level(32, 12, 12, 12);
        weapon.times = robot_.by_level(64, 32, 32, 32);
        weapon.shots = weapon.rest = 0;
        go_to(arm, rises);
        around_.play(lifts_weapon);
    }
    if (shared_phase(arm, opens_for_rocket) || !weapon.ended) return;
    switch (phase(arm)) {
        case opens_for_rocket: return go_to(arm, sends_rocket);
        case sends_rocket: {
            if (--weapon.times != 0) return;
            go_to(arm, recoils);
            const int speed = robot_.by_level(384, 448, 512, 576);
            const int more = robot_.by_level(32, 32, 48, 48);
            if (robot_.it().level != 0)
                around_.make(std::make_unique<Missile>(around_, robot_.it(), Missile::Plan{.from = muzzle(arm, -14), .speed = speed, .acceleration = more, .waits = 16, .turn = 32, .steps = 80, .strike = 96}));
            else
                around_.make(std::make_unique<Rocket>(around_, robot_.it(), Rocket::Plan{.from = muzzle(arm, -14), .speed = {speed, 0}, .acceleration = {more, 0}, .strike = 96}));
            return;
        }
        case recoils:
            weapon.rest = robot_.by_level(32, 24, 18, 14);
            return go_to(arm, is_ready);
        default: return;
    }
}

void GreatRobotArms::shoot(int arm) {
    Weapon& weapon = weapons_[static_cast<std::size_t>(arm)];
    if (begins(arm)) {
        weapon.shots = robot_.by_level(27, 36, 45, 45);
        weapon.wait = robot_.by_level(32, 12, 12, 12);
        weapon.times = robot_.by_level(64, 32, 24, 24);
        weapon.rest = 0;
        go_to(arm, rises);
        around_.play(lifts_weapon);
    }
    if (shared_phase(arm, lifts_gun)) return;
    const bool low = robot_.aims_low_;
    switch (phase(arm)) {
        case lifts_gun:
            if (weapon.ended) go_to(arm, low ? aims_low : aims);
            return;
        case aims:
        case aims_low:
            go_to(arm, low ? aims_low : aims);
            if (!weapon.ended || --weapon.times != 0) return;
            weapon.times = 16;
            weapon.rest = 0;
            return go_to(arm, low ? fires_low : fires);
        case fires:
        case fires_low:
            weapon.shots = in_16_bits(weapon.shots - 1);
            if (weapon.rest == 1) send_bullet(arm);
            weapon.rest = (weapon.rest + 1) & 0xff;
            if (!weapon.ended) return;
            if (weapon.shots > 0) {
                weapon.rest = 0;
                weapon.sprite.begin_again();
                return;
            }
            if (weapon.times == 15) send_smoke(arm);
            if (--weapon.times == 0) go_to(arm, lowers_gun);
            return;
        case lowers_gun:
            if (!weapon.ended) return;
            weapon.rest = robot_.by_level(32, 24, 18, 14);
            return go_to(arm, is_ready);
        default: return;
    }
}

namespace {
constexpr std::array<Body::Pair, 2> guns{{{32, -6}, {-8, -8}}};
}

void GreatRobotArms::send_bullet(int arm) {
    const int speed = chance(256) | 0x400;
    const auto angle = static_cast<std::size_t>(chance(32) + (robot_.aims_low_ ? 125 : 41));
    const int across = engine::sine_wave()[angle + engine::full_turn / 4];
    const int down = engine::sine_wave()[angle];
    around_.make(std::make_unique<Bullet>(around_, robot_.it(), Bullet::Plan{.from = guns[static_cast<std::size_t>(arm)], .speed = {speed * across >> 14, speed * down >> 14}, .acceleration = {across >> 9, down >> 9}, .strike = 98}));
}

void GreatRobotArms::send_smoke(int arm) {
    const Body::Pair from = guns[static_cast<std::size_t>(arm)];
    puff(around_, robot_.it(), {from.x, from.y}, Puff::moving(smoke, {0, -0x100}, {0, 16}, around_));
}

void GreatRobotArms::send_rocket_from_hatch() {
    Weapon& weapon = weapons_[hatch];
    if (begins(hatch)) {
        weapon.wait = robot_.by_level(64, 16, 16, 16);
        weapon.shots = weapon.times = weapon.rest = 0;
        weapon.sprite.variant = opens;
    }
    if (!weapon.ended) return;
    switch (weapon.sprite.variant) {
        case opens: weapon.sprite.variant = holds_rocket; return;
        case holds_rocket: {
            if (--weapon.wait >= 0) return;
            const int speed = robot_.by_level(64, 128, 192, 256);
            const int more = robot_.by_level(16, 28, 22, 24);
            const auto part = [](int value) { return value * 181 >> 8; };  // of it for each direction, when it flies down at half a right angle
            const bool goes_down = robot_.distance_x() < 0x3c00;
            weapon.sprite.variant = closes;
            around_.make(std::make_unique<Rocket>(around_, robot_.it(), Rocket::Plan{.from = {8, 28},
                                                                                       .speed = goes_down ? Body::Pair{part(speed), part(speed)} : Body::Pair{speed, 0},
                                                                                       .acceleration = goes_down ? Body::Pair{part(more), part(more)} : Body::Pair{more, 0},
                                                                                       .strike = 100}));
            return;
        }
        case closes:
            weapon.sprite.variant = 0;
            return put_away(hatch);
        default: return;
    }
}

void GreatRobotArms::send_missiles_from_hatch() {
    Weapon& weapon = weapons_[hatch];
    if (begins(hatch)) {
        weapon.wait = robot_.by_level(64, 16, 16, 16);
        weapon.shots = weapon.times = 0;
        weapon.rest = robot_.is_strong() ? std::min(around_.tools().random.next() / 0x5555, 2) + 2 : 1;
        weapon.sprite.variant = opens_wide;
    }
    if (!weapon.ended) return;
    switch (weapon.sprite.variant) {
        case opens_wide:
        case opens_once_more: weapon.sprite.variant = holds_missile; return;
        case holds_missile:
            if (--weapon.wait >= 0) return;
            weapon.sprite.variant = has_sent;
            around_.make(std::make_unique<Missile>(around_, robot_.it(), Missile::Plan{.from = {8, 32}, .speed = robot_.by_level(160, 192, 256, 288), .acceleration = robot_.by_level(16, 18, 24, 32),
                                                                                         .waits = 6, .turn = 64, .steps = 96, .strike = 99}));
            return;
        case has_sent:
            if (--weapon.rest != 0) {
                weapon.wait = robot_.by_level(24, 8, 8, 8);
                weapon.sprite.variant = opens_once_more;
            } else {
                weapon.sprite.variant = closes_again;
            }
            return;
        case closes_again:
            weapon.sprite.variant = 0;
            return put_away(hatch);
        default: return;
    }
}

void GreatRobotArms::begin_to_lie() {
    struct Piece {
        std::size_t part;
        std::uint8_t picture;
        std::uint8_t colours;
    };
    constexpr std::array<Piece, 3> pieces{{{0, 7, 0}, {2, 8, 3}, {3, 9, 5}}};
    is_broken_ = true;
    for (const auto& [part, picture, colours] : pieces) {
        body_[part].show({broken_pictures, picture});
        body_[part].palette = static_cast<std::uint8_t>(colours_[part]);
    }
    for (const auto& [part, picture, colours] : pieces) around_.pictures().load_colours({broken_pictures, colours}, colours_[part] & 15);
}

void GreatRobotArms::draw() {
    const auto show = [this](ThingSprite& sprite, Body::Pair place) {
        const bool ended = animate_apart(sprite);
        show_at(place, sprite);
        return ended;
    };
    ThingState::Flags& flags = me().flags;
    if (is_broken_) {
        for (const std::size_t part : {0u, 2u, 3u}) flags.ended |= show(body_[part], me().place);
        flags.picture_was_lost = false;
        return;
    }
    for (ThingSprite& part : body_) show(part, me().place);
    flags.repeats = flags.ended = false;
    for (int i = 0; i <= hatch; ++i) {
        Weapon& weapon = weapons_[static_cast<std::size_t>(i)];
        flags.ended = weapon.ended = false;
        const bool is_in_use = is_busy(me(), i);
        if (!is_in_use && i != hatch) continue;
        if (!is_in_use) weapon.sprite.variant = is_closed;
        flags.repeats = !is_in_use;
        // The weapons move with the body
        const engine::SpriteBox& box = body_.back().boxes[ThingState::body_box];
        flags.ended = show(weapon.sprite, {me().place.x - (box.left + 64) * parts_of_pixel, me().place.y + (box.top - 40) * parts_of_pixel / 2});
        flags.repeats = false;
        weapon.ended = is_in_use && flags.ended;
    }
    flags.picture_was_lost = false;
}

}  // namespace game
