#include "Game/Enemies/Fighters/Krillin.hpp"

#include "Game/Things/Pictures/Puff.hpp"

#include <algorithm>
#include <array>

namespace game {

bool Krillin::enter() {
    const engine::AnimationName picture = is_strong() ? engine::AnimationName{4, 27} : engine::AnimationName{53, 47};
    if (!come({.looks = "krillin-enemy", .box = {-12, -10, 12, 9}, .first_hit_step = 61, .tiles = 30, .picture = picture})) return false;
    if (is_strong()) {
        it().power = static_cast<std::int8_t>(it().power + 12);
        it().defence = static_cast<std::int8_t>(it().defence + 5);
        begin_to_wait();
        return true;
    }
    const bool only_talks = place().variant != 0;
    start(only_talks ? &Krillin::go_off : &Krillin::come_in, stands_there);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    if (only_talks) it().flags.looks_left = false;
    return true;
}

void Krillin::come_in() {
    if (talk_is_over()) {
        look_at_player();
        return begin_right_here({0x7a00, 0x1ee00});
    }
    if (it().timer != 0) {
        if (cue() > 1) recover();
        return;
    }
    if (cue() == 0 || !follow(around_.data().path("krillin-intro"))) return;
    it().flags.repeats = true;
    begin_next_path();
}

void Krillin::go_off() {
    static constexpr std::array ways{"krillin-leave", "krillin-leave-3", "krillin-leave-4", "krillin-leave-2"};
    if (talk_is_over()) return it().vanish();
    const auto now = static_cast<std::size_t>(it().timer);
    if (cue() <= it().timer) return;
    if (now > 0) it().flags.repeats = true;
    if (!follow(around_.data().path(ways.at(now)))) return;
    const bool is_last = now + 1 == ways.size();
    if (now == 0 || is_last) it().flags.repeats = true;
    if (!is_last) return begin_next_path();
    it().flags.gone = true;
    it().health = 0;
}

void Krillin::choose() {
    struct Shares {
        int wait, walk, hop, run, hop_back, jump, near;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const bool has_wall_behind = it().contact.wall_behind;
    Shares shares{};
    if (distance < 0x2000) {
        shares = has_wall_behind ? Shares{0, 1, 7, 0, 0, 2, 6} : Shares{0, 1, 2, 0, 5, 2, 6};
    } else if (distance < 0x5000) {
        shares = is_strong() ? Shares{3, 2, 1, 1, 2, 2, 5} : Shares{4, 2, 1, 0, 2, 2, 5};
        if (has_wall_behind) {
            shares.hop = 3;
            shares.hop_back = 0;
        }
    } else if (distance < 0x7800) {
        shares = is_strong() ? Shares{2, 2, 2, 2, 1, 2, 5} : Shares{2, 3, 2, 0, 1, 3, 5};
    } else {
        shares = is_strong() ? Shares{1, 2, 3, 2, 0, 4, 4} : Shares{1, 3, 4, 0, 0, 4, 4};
    }
    switch (pick(number, {shares.wait, shares.walk, shares.hop, shares.run, shares.hop_back, shares.jump, shares.near})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_walk(walks, by_level(0x130, 0x140, 0x150, 0x160) + (is_strong() ? 0x30 : 0));
        case 2: return begin_to_hop();
        case 3: return begin_to_run();
        case 4: return begin_to_hop_back();
        case 5: return begin_to_jump(after_him);
        case 6: return choose_near();
        default: return;
    }
}

void Krillin::choose_near() {
    struct Shares {
        int combination, rush, strike_up, single_rush, wave;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x1c00 ? Shares{7, 1, 7, 1, 0} : distance < 0x7400 ? Shares{2, 8, 1, 3, 2} : Shares{1, 4, 1, 4, 6};
    if ((place().flags & 0x100) == 0 && it().level == 0) {
        shares.single_rush += shares.wave;
        shares.wave = 0;
    }
    switch (pick(number, {shares.combination, shares.rush, shares.strike_up, shares.single_rush, shares.wave})) {
        case 0: return begin_combination();
        case 1: return begin_to_rush();
        case 2: return begin_to_strike_up();
        case 3:
            begin_to_rush();
            it().path_step = 0;
            return;
        case 4: return begin_wave();
        default: return;
    }
}

void Krillin::wait_nearby() {
    look_at_player();
    const bool looks_up = it().timer % 8 == 0 && (chance(2) != 0 || is_quick());
    if (looks_up && sees_opponent(-28, -40, 64, 88) && it().timer > 12) it().timer = 12;
}

bool Krillin::attacks_on_his_way() {
    if (!is_quick() || !sees_opponent(-12, -40, 48, 80)) return false;
    choose_near();
    return true;
}

void Krillin::begin_to_run() {
    start(&Krillin::run, runs);
    look_at_player();
    it().speed.y = 0;
    go(by_level(0x2a0, 0x300, 0x300, 0x400));
    it().timer = 3;
    it().flags.repeats = true;
}

void Krillin::run() {
    if (sees_opponent(-12, -40, 48, 80)) return choose_near();
    if (!ended() && !it().contact.wall_ahead) return;
    if (--it().timer <= 0) {
        it().more().stands_firm = false;
        return choose();
    }
    if (it().timer == 1) it().flags.repeats = false;
}

void Krillin::begin_to_hop() {
    start(&Krillin::hop, hops);
    look_at_player();
    leave_ground_by_hop(chance(256) + 0x240, 0x120);
}

void Krillin::begin_to_hop_back() {
    start(&Krillin::hop, hops_back);
    look_at_player();
    leave_ground_by_hop(-(chance(256) + 0x240), 0x120);
}

void Krillin::leave_ground() {
    it().set_speed(0, it().path_time == after_him ? -0x480 : -0x6a0);
    if (it().path_time != only_falls) jump_towards(by_level(0x260, 0x280, 0x2a0, 0x2a0));
}

bool Krillin::act_in_air() {
    const bool may_kick = ++it().timer > 6 && (it().path_time == after_strike || is_quick());
    if (may_kick && sees_opponent(0, -8, 32, 32)) {
        begin_to_kick();
        return false;
    }
    if (it().path_time != only_falls) steer_to_opponent(0x800, 0x1000);
    return true;
}

void Krillin::begin_to_kick() {
    begin_attack(&Krillin::kick, kicks_in_air);
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(8, 6, 4, 3));
    strike_with(104, swings);
    show_fury_once(colours_of_fury());
}

void Krillin::kick() {
    if (stands()) return end_kick_on_ground();
    if (ended()) end_kick_in_air();
}

void Krillin::begin_combination() {
    begin_attack(&Krillin::strike_on, gets_ready);
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(8, 6, 4, 3));
}

void Krillin::strike_on() {
    if (!ended()) return;
    const auto goes_on = [this] { return it().flags.has_struck && (chance(2) != 0 || is_quick()); };
    const auto stop = [this] {
        it().more().stands_firm = false;
        choose();
    };
    switch (it().step) {
        case gets_ready:
            if (--it().timer != 0) return;
            it().step = first_strike;
            return strike_with(102, swings);
        case first_strike:
            if (!goes_on()) return stop();
            it().step = second_strike;
            return strike_with(102, swings_again);
        case second_strike:
            if (!goes_on()) return stop();
            it().step = third_strike;
            if (chance(2) != 0) it().step = strikes_wide;
            return strike_with(103, swings_hard);
        case third_strike: return stop();
        default:
            it().more().stands_firm = false;
            begin_to_wait();
    }
}

void Krillin::begin_to_strike_up() {
    begin_attack(&Krillin::strike_up, gets_ready);
    it().speed.x = 0;
    it().speed.y = std::max<std::int16_t>(it().speed.y, -0x60);
    it().timer = static_cast<std::int16_t>(by_level(8, 6, 4, 3));
}

void Krillin::strike_up() {
    if (!ended()) return;
    if (it().step == gets_ready) {
        if (--it().timer != 0) return;
        it().step = strikes_up;
        return strike_with(106, swings);
    }
    if (it().flags.has_struck) return begin_to_jump(after_strike);
    it().more().stands_firm = false;
    choose();
}

// `path_step` counts how often he comes back, `path_time` keeps how far he goes
void Krillin::begin_to_rush() {
    begin_attack(&Krillin::rush, gets_ready);
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(32, 20, 18, 16));
    if (is_strong()) it().timer >>= 1;
    it().count = distance_x() > 0x5000 ? 20 : 12;
    it().path_time = static_cast<std::uint8_t>(it().count);
    show_fury_once(colours_of_fury());
    if (is_furious()) it().timer >>= 1;
    int times = 1;
    if (it().level != 0) times += chance(2);
    if (is_strong()) times += chance(2);
    it().path_step = static_cast<std::uint8_t>(times);
}

void Krillin::rush() {
    constexpr int usual_speed = 16;
    switch (it().step) {
        case gets_ready:
            if (!ended() || --it().timer != 0) return;
            it().step = begins_rush;
            strike(105);
            go(by_level(0x380, 0x400, 0x480, 0x480) + (is_strong() ? 96 : 0));
            dust(around_, it(), {24, 9});
            debris(around_, it(), {24, 9}, Debris::Kind::any_of_three, Debris::Start::flies_up);
            around_.play(swings);
            it().sprite.speed = usual_speed;
            return;
        case begins_rush:
            if (!ended()) return;
            it().step = rushes;
            it().flags.repeats = true;
            it().flags.ended = false;
            [[fallthrough]];
        case rushes:
            if (--it().count >= 0) return;
            it().step = ends_rush;
            it().flags.repeats = false;
            return;
        case ends_rush:
            slow_down(72);
            if (!ended()) return;
            if (it().path_step != 0) {
                --it().path_step;
                it().timer = 0;
                if (is_strong()) it().sprite.speed = 2 * usual_speed;
                if (it().level != 0) it().sprite.speed = 4 * usual_speed;
                it().step = turns_round;
                return;
            }
            it().sprite.speed = usual_speed;
            end_shown_fury();
            it().more().stands_firm = false;
            return begin_to_wait();
        default:
            slow_down(72);
            if (!ended()) return;
            it().sprite.speed = usual_speed;
            if (++it().timer > 4 || it().level != 0) turn_for_next_rush();
    }
}

void Krillin::turn_for_next_rush() {
    constexpr int near = 48;
    it().set_speed(0, 0);
    if (is_weakened()) {
        look_at_player();
        const int x = it().place.x >> 8;
        if (x < it().limits[0] + near) it().flags.looks_left = false;
        if (x > it().limits[2] - near) it().flags.looks_left = true;
    } else {
        it().flags.looks_left = !it().flags.looks_left;
    }
    it().timer = 1;
    it().count = it().path_time;
    it().step = gets_ready;
}

void Krillin::begin_wave() {
    begin_to_send(WavePower::beam, by_level(64, 56, 52, 48));
    show_fury_once(colours_of_fury());
    if (is_furious()) it().timer >>= 1;
}

}  // namespace game
