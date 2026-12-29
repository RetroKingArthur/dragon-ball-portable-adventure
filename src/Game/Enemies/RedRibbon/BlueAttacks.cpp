// How the general attacks: he dives, strikes, makes the player stand still and lets stones fly.
#include "Game/Enemies/RedRibbon/Blue.hpp"

#include "Engine/Core/Maths/Sine.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int runs_off = 202;  // sounds
constexpr int swings = 300;
constexpr int swings_wide = 301;

}  // namespace

void Blue::begin_to_dive() {
    begin_attack(&Blue::dive, gets_ready_to_dive);
    it().speed.y = -0x200;
    strike(69);
    it().more().own_29 = false;
}

void Blue::dive() {
    if (stands()) {
        it().speed.y = 0;
        end_attack();
        return choose();
    }
    if (it().step == ends_dive) slow_down(0x40);
    if (!ended()) return;
    switch (it().step) {
        case gets_ready_to_dive:
            it().step = dives;
            it().set_speed(it().ahead(0x380), 0x6a0);
            return around_.play(swings_wide);
        case dives:
            if (++it().timer <= 24) return;
            it().step = ends_dive;
            return end_attack();
        default: return begin_to_fall();
    }
}

void Blue::begin_to_punch() {
    begin_attack(&Blue::punch, punches);
    strike(67);
    show_fury_if_due("blue");
    around_.play(swings);
}

void Blue::punch() {
    if (strikes_in_a_row()) {
        end_fury_if_due();
        end_attack();
        if (it().flags.has_struck) return begin_to_kick();
    }
    if (!ended()) return;
    end_fury_if_due();
    end_attack();
    it().more().own_29 = false;
    choose();
}

void Blue::begin_to_kick() {
    begin_attack(&Blue::kick, kicks);
    strike(68);
    show_fury_if_due("blue");
    if (!strikes_in_a_row()) return;
    it().step = dashes;
    it().flags.repeats = true;
    go(by_level(0x400, 0x500, 0x600, 0x600));
    around_.play(runs_off);
}

void Blue::kick() {
    if (it().step == dashes) {
        if (!sees_opponent(0, -18, 4, 40) && ++it().timer <= 16) return;
        it().step = kicks;
        it().flags.repeats = false;
        it().sprite.speed = 24;
        it().speed.x = 0;
        return around_.play(swings_wide);
    }
    if (!ended()) return;
    end_fury_if_due();
    end_attack();
    if (!strikes_in_a_row()) return choose();
    chance(2) != 0 ? begin_to_blast() : begin_to_jump(Jump::to_dive);
}

void Blue::begin_to_blast() {
    begin_attack(&Blue::blast, gathers);
    it().timer = in_16_bits(by_level(16, 14, 12, 10));
    it().more().own_29 = false;
    if (is_furious()) it().timer >>= 1;
    show_fury_if_due("blue");
}

void Blue::blast() {
    if (it().step == gathers && it().level != 0) look_at_player();
    if (!ended()) return;
    switch (it().step) {
        case gathers: {
            if (--it().timer >= 0) return;
            it().step = blasts;
            constexpr int bullets = 8;
            for (int i = 0; i < bullets; ++i) {
                const int speed = chance(256) + 0x500;
                const auto angle = static_cast<std::size_t>((chance(64) - 31) & (engine::full_turn - 1));
                const int faster = chance(16) + 24;
                const auto part = [&](int of) {
                    return Body::Pair{of * engine::sine_wave()[angle + engine::full_turn / 4] >> 14, of * engine::sine_wave()[angle] >> 14};
                };
                around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {12, -8}, .speed = part(speed), .acceleration = part(faster), .strike = 70}));
            }
            return around_.play(608);
        }
        case blasts:
            it().step = ends_blast;
            end_fury_if_due();
            return end_attack();
        default: return choose();
    }
}

void Blue::begin_to_stare() {
    begin_attack(&Blue::stare, begins_to_stare);
    it().timer = in_16_bits(by_level(24, 12, 12, 12));
    look_strange(19);
}

void Blue::stare() {
    switch (it().step) {
        case begins_to_stare:
            if (!ended()) return;
            it().step = stares;
            it().flags.repeats = it().timer != 1;
            return;
        case stares:
            look_at_player();
            if (--it().timer < 0) {
                it().step = sends_wave;
                it().flags.repeats = false;
                around_.make(std::make_unique<StrangeLight>(around_, &it()));
            }
            if (it().timer == 1) it().flags.repeats = false;
            return;
        case sends_wave:
            if (it().age == 0xc0) around_.make(std::make_unique<FreezingWave>(around_, &it()));
            if (ended()) it().step = holds_wave;
            return;
        case holds_wave:
            if (!ended() && !around_.is_player_dizzy()) return;
            it().step = ends_wave;
            it().flags.repeats = false;
            return;
        default:
            if (!ended()) return;
            end_attack();
            around_.is_player_dizzy() ? choose_attack() : choose();
    }
}

void Blue::begin_with_stones() {
    it().more().own_28 = false;
    begin_attack(&Blue::use_stones, looks_for_stones);
    it().timer = in_16_bits(by_level(24, 12, 12, 12));
    it().count = in_16_bits(by_level(24, 6, 6, 6));
    look_strange(24);
    choose_stones();
    see_how_high();
    if (it().path_step == static_cast<int>(StrangeStone::Kind::comes_from_side)) it().count = 24;
}

// Kept in `path_step`
void Blue::choose_stones() {
    using enum StrangeStone::Kind;
    auto kind = static_cast<StrangeStone::Kind>(std::min(around_.tools().random.next() / 0x3333, 4));
    if (!is_weakened()) {
        if (it().level == 0) {
            if (kind == huge)
                kind = falls;
            else if (kind == flies_to_him)
                kind = falls_on_him;
            else if (kind == comes_from_side && chance(2) != 0)
                kind = falls;
        }
    } else {
        if (kind == falls || chance(2) != 0) kind = flies_to_him;
        if (it().level != 0 && (kind == falls_on_him || chance(2) != 0)) kind = comes_from_side;
    }
    it().path_step = static_cast<std::uint8_t>(kind);
}

// How far the player is above him, for the stones from the side
void Blue::see_how_high() { it().own_time = in_16_bits((it().place.y - opponent().place.y) >> 8); }

void Blue::throw_now_and_then() {
    if (around_.level().steps % 8 == 0) around_.make(std::make_unique<StrangeStone>(around_, it(), it().own_time, StrangeStone::Kind::comes_from_side));
}

void Blue::use_stones() {
    using enum StrangeStone::Kind;
    const auto kind = static_cast<StrangeStone::Kind>(it().path_step);
    switch (it().step) {
        case looks_for_stones: {
            if (it().age == 32) look_strange(24);
            look_at_player();
            if (!ended()) return;
            it().step = calls_stones;
            it().flags.repeats = false;
            const int stones = kind == comes_from_side ? 0 : kind != huge ? 8 : it().level != 0 && is_weakened() ? 2 : 1;
            for (int i = 0; i < stones; ++i) around_.make(std::make_unique<StrangeStone>(around_, it(), i, kind));
            return;
        }
        case calls_stones:
            around_.make(std::make_unique<StrangeLight>(around_, &it()));
            it().step = lifts_arms;
            return;
        case lifts_arms:
            if (!ended()) return;
            it().flags.repeats = true;
            it().step = holds_stones;
            return;
        case holds_stones:
            if (kind == comes_from_side && it().timer == 4) around_.flash();
            if (--it().timer < 0) {
                if (kind == comes_from_side) around_.flash();
                it().step = kind == falls || kind == falls_on_him ? lowers_arms : throws_stones;
                it().flags.repeats = false;
            }
            if (it().timer == 1) it().flags.repeats = false;
            return;
        case throws_stones:
            if (kind == comes_from_side && it().age >= 0xc0) {
                if (it().age == 0xc0) see_how_high();
                throw_now_and_then();
            }
            if (!ended()) return;
            it().step = goes_on_throwing;
            it().flags.repeats = true;
            return;
        case goes_on_throwing:
            if (kind == comes_from_side) throw_now_and_then();
            if (--it().count >= 0) return;
            it().step = ends_throwing;
            it().flags.repeats = false;
            return;
        default:
            if (!ended()) return;
            end_attack();
            begin_to_wait();
    }
}

}  // namespace game
