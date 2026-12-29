#include "Game/Enemies/PilafsMachines/RoundRobot.hpp"

#include "Game/Enemies/Grip.hpp"
#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {
constexpr int pictures = 131;  // of its flames
constexpr int leaps = 402;     // sounds
constexpr int swishes = 502;
constexpr int reaches = 413;
constexpr int comes_down = 609;
constexpr int crashes = 610;
constexpr int fast = 24;  // of the animation

void only_goes_along(ThingState::Flags& flags) { flags.is_still = flags.goes_through = flags.stays_when_far = flags.goes_with_owner = true; }
}  // namespace

bool RoundRobot::enter() {
    const engine::AnimationName picture{static_cast<std::uint16_t>(around_.data().figure("round-robot", place().colour)), 0};
    if (!come({.looks = "round-robot", .box = {-20, -20, 20, 3}, .first_hit_step = first_hit, .tiles = 48, .picture = picture})) return false;
    PlacedFlags& more = it().more();
    more.is_heavy = more.keeps_being_hit = more.is_machine = more.ends_in_own_way = more.unknown_14 = true;
    begin_in_talk(it().variant != 0 ? &RoundRobot::leave_level : &RoundRobot::wait_for_fight);
    around_.make(std::make_unique<RoundRobotArms>(around_, &it()));
    return true;
}

void RoundRobot::strike_back() {
    if (chance(4) != 0) return begin_to_strike(chance(2) == 0 ? draws_back : lifts_arm);
    has_wall_ahead() ? begin_to_strike(lifts_arm) : begin_to_burn();
}

void RoundRobot::choose() {
    struct Shares {
        int bomb, step_back, step, walk_back, walk, punch, swing, burn, jump, high_jump;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const bool may_do_all = is_strong() || is_alone();
    look_at_player();
    Shares shares = distance < 0x1800   ? Shares{1, 3, 0, 4, 0, 4, 2, 1, 1, 0}
                    : distance < 0x3000 ? Shares{2, 2, 0, 2, 0, 3, 3, 2, 2, 0}
                    : distance < 0x4800 ? (may_do_all ? Shares{3, 0, 3, 0, 2, 0, 2, 3, 2, 1} : Shares{3, 0, 3, 0, 2, 0, 2, 3, 3, 0})
                                        : (may_do_all ? Shares{3, 0, 4, 0, 3, 0, 0, 2, 2, 2} : Shares{3, 0, 4, 0, 3, 0, 0, 2, 4, 0});
    if (distance < 0x3000 && opponent().place.y < it().place.y - 0x2a00) {  // he is above it
        shares.swing = 6;
        shares.punch = 0;
    }
    if (has_wall_ahead()) {
        shares.swing += shares.burn;
        shares.burn = 0;
    }
    switch (pick(number, {shares.bomb, shares.step_back, shares.step, shares.walk_back, shares.walk, shares.punch, shares.swing, shares.burn, shares.jump, shares.high_jump})) {
        case 0: return it().level != 0 || is_alone() ? begin_to_throw() : begin_to_wait();
        case 1: return begin_to_walk(walks_back, 1);
        case 2: return begin_to_walk(walks, 1);
        case 3: return begin_to_walk(walks_back, 2);
        case 4: return begin_to_walk(walks, 2);
        case 5: return begin_to_strike(draws_back);
        case 6: return begin_to_strike(lifts_arm);
        case 7: return begin_to_burn();
        case 8: return begin_to_jump(false);
        case 9: return begin_to_jump(true);
        default: return;
    }
}

void RoundRobot::choose_after_walk() {
    struct Shares {
        int punch, swing, burn, jump, high_jump;
    };
    const int number = chance(16);
    const int distance = distance_x();
    look_at_player();
    Shares shares = distance < 0x3000   ? Shares{4, 4, 8, 0, 0}
                    : distance < 0x4800 ? (is_strong() ? Shares{0, 3, 3, 7, 3} : Shares{0, 3, 3, 10, 0})
                                        : (is_strong() ? Shares{0, 0, 5, 8, 3} : Shares{0, 0, 5, 11, 0});
    if (has_wall_ahead()) {
        shares.swing += shares.burn;
        shares.burn = 0;
    }
    switch (pick(number, {shares.punch, shares.swing, shares.burn, shares.jump, shares.high_jump})) {
        case 0: return begin_to_strike(draws_back);
        case 1: return begin_to_strike(lifts_arm);
        case 2: return begin_to_burn();
        case 3: return begin_to_jump(false);
        case 4: return begin_to_jump(true);
        default: return;
    }
}

void RoundRobot::begin_attack(void (RoundRobot::*what)(), Step step) {
    start(what, step);
    it().set_speed(0, 0);
    it().more().stands_firm = true;
}

void RoundRobot::show_anger_and_hurry() {
    if (is_furious()) it().timer = in_16_bits(it().timer >> 1);
    show_anger();
}

// What is still seen of it can be stopped again
void RoundRobot::end_attack() {
    it().more().stands_firm = false;
    calm_down_again();
}

void RoundRobot::begin_to_wait() {
    if (it().health <= 0) {
        begin_to_break(breaks, {16, 32});
        it().hits = 0;
        it().flags.never_falls = false;
        return;
    }
    start(&RoundRobot::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(56, 48, 28, 28));
    const bool goes_on_at_once = is_alone() ? chance(2) != 0 : it().level == 0 ? false : it().level == 1 ? chance(4) == 0 : chance(2) != 0;
    if (goes_on_at_once) choose();
}

void RoundRobot::wait() {
    do_not_sink();
    if (--it().timer != 0) return;
    look_at_player();
    it().timer = in_16_bits(by_level(56, 48, 28, 28));
    choose();
}

void RoundRobot::begin_to_walk(Step step, int steps) {
    start(&RoundRobot::walk, step);
    look_at_player();
    it().set_speed(it().ahead(step == walks ? 0x100 : -0x100), 0);
    it().count = in_16_bits(steps);
    it().timer = it().speed.x;
    if (is_strong() && chance(2) != 0) it().sprite.speed = fast;
    it().path_step = static_cast<std::uint8_t>(steps);
}

void RoundRobot::walk() {
    const bool has_both_feet_down = (it().age >= 0xe0 && it().age <= 0x180) || it().age >= 0x260;
    it().speed.x = has_both_feet_down ? std::int16_t{0} : it().timer;
    if (!ended()) return;
    if (it().count <= 2) it().flags.repeats = false;
    if (--it().count == 0) choose_after_walk();
}

void RoundRobot::begin_to_strike(Step step) {
    const bool is_punch = step == draws_back;
    begin_attack(&RoundRobot::use_fists, step);
    look_at_player();
    it().timer = in_16_bits(is_punch ? by_level(12, 8, 3, 3) : by_level(16, 12, 6, 6));
    it().count = in_16_bits(by_level(14, 10, 6, 5));
    strike(is_punch ? 59 : 60);
    show_anger_and_hurry();
}

void RoundRobot::use_fists() {
    if (!ended()) return;
    if (it().step == draws_back || it().step == lifts_arm) {
        if (--it().timer != 0) return;
        ++it().step;
        around_.play(swishes);
        return;
    }
    if (it().more().stands_firm) end_attack();
    if (--it().count == 0) begin_to_wait();
}

void RoundRobot::begin_to_throw() {
    begin_attack(&RoundRobot::throw_bomb, distance_x() > 0x480f ? throws_high : throws_low);
    it().age = 0;
    look_at_player();
    it().timer = in_16_bits(by_level(16, 12, 6, 6));
    it().count = in_16_bits(by_level(14, 10, 6, 5));
    it().does[ThingState::strike_box] = 0;
    show_anger();
    around_.make(std::make_unique<BombInHand>(around_, &it()));
}

void RoundRobot::throw_bomb() {
    const auto send = [this](Body::Pair from, int up) {
        around_.make(std::make_unique<RoundBomb>(around_, it(), RoundBomb::Plan{.from = from, .speed = {chance(256) + 0x140, up}}));
    };
    const bool is_low = it().step == throws_low;
    if (!is_low && it().age == 96) send({40, -58}, -0x180);
    if (!ended() && !(is_low && it().age == 160)) return;
    if (it().more().stands_firm) {
        if (is_low) send({32, 4}, 0);
        end_attack();
    }
    begin_to_wait();
}

void RoundRobot::begin_to_burn() {
    begin_attack(&RoundRobot::burn, opens);
    it().timer = in_16_bits(by_level(16, 14, 4, 4));
    show_anger_and_hurry();
    around_.play(reaches);
}

void RoundRobot::has_caught_him() {
    it().step = holds;
    it().flags.picture_was_lost = true;
    strike(62);
    it().more().catches = true;
    end_attack();
    if (it().path_step != 0) it().flags.repeats = true;
}

void RoundRobot::burn() {
    if (it().step == reaches_out && it().more().has_caught) return has_caught_him();
    if (!ended()) return;
    switch (it().step) {
        case opens:
            if (--it().timer != 0) return;
            around_.play(reaches);
            it().step = reaches_out;
            if (is_weakened()) it().path_step = 1;  // it burns him twice
            around_.make(std::make_unique<Grip>(around_, it(), Grip::Plan{.looks = "round-robot-hit-box", .reaches = reaches_out, .last = burns,
                                                                             .times = it().path_step != 0 ? std::vector{31, 18, 17, 16, -1} : std::vector{31, 18, -1},
                                                                             .follows_age = true, .shown_by = Grip::Pictures{4, 7}}));
            return;
        case reaches_out:
            it().flags.repeats = true;
            it().timer = in_16_bits(by_level(2, 2, 1, 1));
            it().step = reached_nobody;
            return end_attack();
        case holds:
            it().step = burns;
            around_.make(std::make_unique<RoundRobotFlames>(around_, &it()));
            return;
        case burns:
            if (it().path_step != 0) {
                it().path_step = 0;
                it().flags.repeats = false;
                return;
            }
            it().more().catches = false;
            return begin_to_wait();
        case reached_nobody:
            if (--it().timer != 0) return;
            it().flags.repeats = false;
            it().step = closes;
            return;
        default: return begin_to_wait();
    }
}

// The high one shakes the level
void RoundRobot::begin_to_jump(bool high) {
    begin_attack(&RoundRobot::jump, crouches);
    look_at_player();
    strike(high ? 66 : 61);
    const bool is_wild = is_weakened() && it().level != 0;
    if (!high && is_wild)
        it().timer = in_16_bits(std::min(around_.tools().random.next() / 0x5555, 2));
    else
        it().timer = in_16_bits(chance(2));
    if (high)
        it().count = 1;
    else
        it().path_step = static_cast<std::uint8_t>(chance(2));
    if (is_wild) it().sprite.speed = fast;
    it().path_time = high ? 24 : 12;
}

void RoundRobot::leap() {
    const bool is_far = it().path_step != 0;
    const bool is_high = it().count != 0;
    it().set_speed(it().ahead(is_far ? 0x200 : 0x100), is_high ? -0x980 : -0x680);
    it().flags.repeats = it().flags.never_falls = true;
    it().step = rises;
}

void RoundRobot::land() {
    constexpr Puff::From below{0, 3};
    const auto throw_piece = [&] { debris(around_, it(), below, Debris::Kind::any_of_three, Debris::Start::flies_up); };
    throw_piece();
    if (it().count != 0) {
        around_.shake(4);
        around_.play(crashes);
        throw_piece();
    } else {
        around_.shake(3);
        around_.play(comes_down);
    }
    dust_on_both_sides({-24, 3});
    it().flags.never_falls = it().flags.repeats = false;
    it().set_speed(0, 0);
    it().step = has_landed;
}

void RoundRobot::jump() {
    if (it().flags.never_falls) go_faster_down(96, 0x800);
    switch (it().step) {
        case crouches:
            if (!ended() || --it().path_time != 0) return;
            it().sprite.speed = 16;
            around_.play(leaps);
            return leap();
        case rises:
            if (it().speed.y > -64) it().step = falls;
            [[fallthrough]];
        case falls:
            if (it().contact.wall_ahead) turn_round();
            if (stands()) land();
            return;
        case has_landed:
            if (!ended()) return;
            if (it().timer == 0) {
                it().step = gets_up;
                it().more().stands_firm = false;
                return;
            }
            --it().timer;
            if (is_weakened() && it().level != 0) look_at_player();
            return leap();
        default:
            if (ended()) begin_to_wait();
    }
}

bool RoundRobotArms::enter() {
    begin_as_look();
    only_goes_along(me().flags);
    me().sprite.palette = maker()->sprite.palette;
    give_picture(30, {0, 0}, InOrder{16});
    return true;
}

void RoundRobotArms::behave() {
    const ThingState* const robot = owner();
    if (robot == nullptr) return;
    me().sprite.show(around_.data().looks("round-robot-part-1").at(static_cast<const PlacedState*>(robot)->step));
    if (me().sprite.animation == 0) me().sprite.begin_again();
}

bool RoundRobotFlames::enter() {
    begin_as_look();
    only_goes_along(me().flags);
    me().sprite.palette = maker()->sprite.palette;
    give_picture(12, {pictures, 21}, InOrder{8});
    return true;
}

void RoundRobotFlames::behave() {
    if (const ThingState* const robot = owner(); robot != nullptr && static_cast<const PlacedState*>(robot)->step != RoundRobot::burns) me().vanish();
}

bool BombInHand::enter() {
    begin_as_look();
    only_goes_along(me().flags);
    return give_picture(9, {138, 8}, InOrder{14});
}

// It lets go where nothing is said about how far before it that is.
Body::Pair BombInHand::place_at(int age) {
    constexpr std::array<Body::Pair, 16> low{{{9, -38}, {9, -38}, {9, -38}, {9, -38}, {9, -38}, {9, -38}, {9, -38}, {32, -20}, {32, -20}, {32, -20}, {32, 4}, {32, 4}, {32, 4}, {32, 4}, {0, 0}, {0, 0}}};
    return low[std::min(static_cast<std::size_t>(age >> 4), low.size() - 1)];
}

void BombInHand::behave() {
    constexpr int behind = -32, behind_until = 7 << 4;  // when it throws high
    const auto* const robot = static_cast<const PlacedState*>(owner());
    if (robot == nullptr) return;
    const bool is_low = robot->step == RoundRobot::throws_low;
    const Body::Pair hand = place_at(robot->age);
    const int before = is_low ? hand.x : robot->age < behind_until ? behind : 0;
    me().place.x += me().ahead(before * parts_of_pixel);
    me().place.y += hand.y * parts_of_pixel;
    if (before == 0) me().timer = 1;
    if (robot->flags.ended || me().timer != 0 || (!is_low && robot->step != RoundRobot::throws_high)) me().vanish();
}

}  // namespace game
