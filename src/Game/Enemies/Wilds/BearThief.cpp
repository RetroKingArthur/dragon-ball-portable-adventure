#include "Game/Enemies/Wilds/BearThief.hpp"

#include "Game/Enemies/DroppedWeapon.hpp"

#include <utility>

namespace game {
namespace {
constexpr const char* furious = "bear-thief";  // these colours
}

bool BearThief::enter() {
    const auto figure = static_cast<std::uint16_t>(around_.data().figure("bear-thief", place().colour));
    if (!come({.looks = "bear-thief", .box = {-16, -40, 16, 18}, .first_hit_step = 12, .tiles = 140, .picture = {figure, 0}})) return false;
    it().more().is_heavy = true;
    start(&BearThief::come_in, stands_there);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    return true;
}

void BearThief::drop_weapon() { around_.make(std::make_unique<DroppedWeapon>(around_, it(), DroppedWeapon::Kind::large_sword)); }

void BearThief::come_in() {
    constexpr int strikes_ground = 8;
    if (talk_is_over()) return begin_right_here({0xda00, 0x12500});
    if (cue() <= it().timer) return;
    if (it().timer == 2 && it().step == strikes_ground && it().age == 0x180) {
        strike_ground();
        around_.shake(4);
    }
    if (it().timer != 0) it().flags.repeats = false;
    constexpr const char* paths[]{"bear-thief-intro", "bear-thief-intro-2", "bear-thief-intro-3"};
    if (!follow(around_.data().path(paths[it().timer]))) return;
    if (it().timer != 1) it().flags.repeats = true;
    if (it().timer == 2) return recover();
    begin_next_path();
}

void BearThief::choose() {
    struct Shares {
        int back, walk, thrust, smash;
    };
    const int number = chance(8);
    const int distance = distance_x();
    int waits = does(&BearThief::wait) ? 0 : 8;
    Shares shares{0, 5, 0, 3};
    if (distance < 0x1800) {
        const bool goes_back = does(&BearThief::walk_back);
        if (!goes_back) waits = 0;
        shares = goes_back ? Shares{4, 0, 3, 1} : Shares{2, 0, 4, 2};
    } else if (distance < 0x3c00) {
        if (!does(&BearThief::walk_back)) waits = 2;
        shares = {1, 0, 4, 2};
    } else if (distance < 0x6000) {
        if (!does(&BearThief::walk)) waits = 2;
        shares = {0, 1, 3, 4};
    }
    switch (pick(number, {waits, shares.back, shares.walk, shares.thrust, shares.smash})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_walk(-160, walks_back);
        case 2: return begin_to_walk(128, walks);
        case 3: return begin_to_thrust();
        case 4: return begin_to_smash();
        default: return;  // he goes on
    }
}

void BearThief::begin_to_wait() {
    start(&BearThief::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().speed.x = 0;
    strike(38);
    it().timer = static_cast<std::int16_t>(by_level(44, 22, 11, 11));
    if (it().level < 2 ? chance(4) == 0 : chance(2) != 0) choose();
}

void BearThief::wait() {
    if (--it().timer != 0) return;
    look_at_player();
    it().timer = static_cast<std::int16_t>(by_level(44, 22, 11, 11));
    choose();
}

void BearThief::begin_to_walk(int speed, Step step) {
    step == walks ? start(&BearThief::walk, step) : start(&BearThief::walk_back, step);
    it().flags.repeats = true;
    if ((is_weakened() || it().level != 0) && chance(2) != 0) {
        it().sprite.speed = 24;
        speed = speed < 0 ? -0x100 : 0x100;
    }
    go(speed);
}

void BearThief::choose_at_end() {
    if (ended()) choose();
}
void BearThief::walk() { choose_at_end(); }
void BearThief::walk_back() { choose_at_end(); }

void BearThief::prepare(int until_strike, int after_it, int number) {
    it().timer = static_cast<std::int16_t>(until_strike);
    it().count = static_cast<std::int16_t>(after_it);
    it().speed.x = 0;
    strike(number);
    it().more().stands_firm = true;
    if (is_furious()) {
        show_fury(furious);
        it().timer >>= 1;
    } else if (is_weakened() && it().level != 0) {
        it().timer >>= 1;
    }
}

void BearThief::end_attack() {
    if (is_furious()) end_fury();
    it().more().stands_firm = false;
}

void BearThief::begin_to_thrust() {
    start(&BearThief::thrust, thrusts);
    prepare(by_level(24, 14, 12, 4), by_level(30, 12, 8, 8), 35);
}

void BearThief::thrust() {
    switch (it().step - thrusts) {
        case 0:
            if (!ended() || --it().timer != 0) return;
            ++it().step;
            return around_.play(306);
        case 1:
            if (ended()) ++it().step;
            return;
        case 2:
            if (--it().count != 0) return;
            end_attack();
            ++it().step;
            return;
        default:
            if (ended()) begin_to_wait();
    }
}

void BearThief::begin_to_smash() {
    start(&BearThief::smash, strikes);
    prepare(by_level(40, 16, 16, 16), by_level(72, 30, 24, 24), 36);
    if (is_furious()) it().count >>= 1;
}

void BearThief::smash() {
    switch (it().step - strikes) {
        case 0:
            if (!ended() || --it().timer != 0) return;
            ++it().step;
            return around_.play(502);
        case 1:
            if (it().age == 0x180) {
                strike_ground();
                around_.make(std::make_unique<SwordWave>(around_, &it()));
                around_.shake(3);
                end_attack();
            }
            if (ended()) ++it().step;
            return;
        case 2:
            if (--it().count == 0) ++it().step;
            return;
        default:
            if (ended()) begin_to_wait();
    }
}

bool SwordWave::enter() {
    constexpr engine::AnimationName look{122, 18};
    constexpr int fast = 0x700;
    constexpr int slow = 0x380;
    begin_as_shot();
    const bool of_player = maker()->kind == ThingState::Kind::player;
    if (of_player)
        me().sprite.set_up(ThingSprite::first_tile + 0x1180, 9, look, 0, {.priority = 2, .keeps_colours = true});
    else if (!give_picture(36, look))
        return false;
    constexpr int fully_charged = 3;
    const bool is_fast = of_player ? maker()->count == fully_charged : static_cast<const PlacedState*>(maker())->level != 0;
    me().flags.goes_through = me().flags.never_falls = me().flags.stays_when_far = me().flags.repeats = true;
    me().speed.x = static_cast<std::int16_t>(me().ahead(is_fast ? fast : slow));
    me().place.x += me().ahead(0x3400);
    me().place.y += 0x1700;
    me().timer = of_player ? 16 : 22;
    strike(37, ThingState::strike_box, of_player ? Power::own : Power::by_setting);
    return true;
}

void SwordWave::behave() {
    if (owner() == nullptr || --me().timer == 0) me().flags.gone = true;
}

}  // namespace game
