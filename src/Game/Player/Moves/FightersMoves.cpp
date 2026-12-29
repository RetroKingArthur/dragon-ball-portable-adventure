// Moves of those who come to the tournament.
#include "Game/Player/Moves/Kinds.hpp"

#include "Engine/Renderer/Fades/ColourFades.hpp"
#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Enemies/Wilds/BearThief.hpp"
#include "Game/Enemies/RedRibbon/NinjaWeapons.hpp"
#include "Game/Enemies/Fighters/Yamcha.hpp"
#include "Game/Things/Shots.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {

// Krillin: everybody on the screen is hit
class BlindingFlash final : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::last; }
    bool enter() override {
        constexpr int strike_number = 24, waits = 16;
        begin_as_shot();
        ThingState& it = me();
        it.set_picture_box(ThingState::strike_box, {-120, -80, 120, 80});
        it.sprite.boxes[ThingState::strike_box].kind = 0;
        strike(strike_number);
        it.flags.goes_through = it.flags.stays_when_far = it.flags.is_still = true;
        it.timer = waits;
        fade(engine::ColourFades::Way::to_white, fast);
        return true;
    }

private:
    void behave() override {
        constexpr int longest = 10;
        ThingState& it = me();
        if (it.timer != 0) {
            --it.timer;
        } else {
            if (it.count == 0) fade(engine::ColourFades::Way::from_white, -fast);
            if (++it.count > longest) it.flags.gone = true;
        }
        const ThingState* const who = owner();
        if (who == nullptr || !is_held(static_cast<const PlayerState&>(*who))) {
            it.timer = 0;
            return;
        }
        it.place = {(around_.camera().x + 120) * 256, (around_.camera().y + 80) * 256};
    }
    static constexpr int fast = 0x400;
    void fade(engine::ColourFades::Way way, int speed) {
        engine::ColourFade& fade = around_.tools().fades.start(1, way);
        fade.kind = engine::ColourFade::Kind::brighter;
        fade.speed = in_16_bits(speed);
    }
    static bool is_held(const PlayerState& who) { return who.action == 42 || who.action == 43; }
};

class BlindingLight final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { raises_hands = 41, shines = 42, lowers_hands = 43 };
        constexpr int flashes = 924, longest = 32;
        PlayerState& it = me();
        stay_on_ground();
        player_.slow_down();
        switch (action()) {
            case raises_hands:
                if (it.flags.ended) look(shines);
                return;
            case shines:
                if (is(0xc0)) {
                    player_.play(flashes);
                    around().make(std::make_unique<BlindingFlash>(around(), it, player_.sheets()));
                }
                if (++it.timer > longest) look(lowers_hands);
                return;
            case lowers_hands:
                if (!it.flags.ended) return;
                player_.be_touchable();
                return stand();
            default: return;
        }
    }
};

// Yamcha: from a run
class SkiddingBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        PlayerState& it = me();
        if (!it.contact.ground) return player_.start(Act::fall);
        it.speed.y = 0;
        if (action() == plan().look) {
            player_.slow_down_fast();
            if (it.flags.ended) stand();
        }
        player_.charge();
        if (it.flags.has_struck && (goes_on_with({Next::strike, Next::jump, Next::wave}) || player_.dashes_again())) return;
        player_.remember_direction();
    }
};

class WaveOfGuard final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { gathers = 49, sends = 50 };
        PlayerState& it = me();
        stay_on_ground();
        if (action() == gathers) {
            if (is(0x60)) around().make(std::make_unique<WaveLight>(around(), it, false));
            if (it.flags.ended && !player_.held(key::strike)) {
                look(sends);
                around().make(std::make_unique<YamchaWave>(around(), it, Body::Pair{14, -12}));
            }
        } else if (action() == sends && it.flags.ended) {
            stand();
        }
        player_.charge();
    }
};

// Yamcha: runs up to somebody; each press strikes once more, more often with a longer charge
class RushingBlows final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr std::array<int, 4> speeds{0x280, 0x300, 0x380, 0x400};
        constexpr int longest = 20;
        PlayerMove::begin();
        PlayerState& it = me();
        const int charge = it.charged_cells >= 0 && it.charged_cells < 3 ? it.charged_cells : 3;
        it.steps_in_act = static_cast<std::int8_t>(charge);
        it.speed.x = in_16_bits(it.ahead(speeds.at(static_cast<std::size_t>(charge))));
        it.flags.repeats = true;
        it.count = longest;
    }
    void step() override {
        enum : std::int16_t { runs = 46, strikes = 47, last_one = 48 };
        PlayerState& it = me();
        stay_on_ground();
        if (player_.jumps()) return;
        switch (action()) {
            case runs:
                if (--it.count < 0) {
                    it.flags.dashes = it.more().sends = false;
                    return stand();
                }
                if (!player_.pressed(key::strike)) return;
                look(strikes);
                blow();
                stop_both_shortly();
                return;
            case strikes:
                player_.slow_down_fast();
                if (it.timer == 0 && player_.pressed(key::strike)) it.timer = 1;
                if (is(0x60) || is(0xc0) || is(0x120)) it.flags.has_struck = false;
                if (!it.flags.ended) return;
                if (it.timer == 0) return end();
                if (it.steps_in_act != 0) {
                    --it.steps_in_act;
                    it.sprite.begin_again();
                    it.timer = 0;
                    return blow();
                }
                return it.flags.has_struck ? begin_last_one() : end();
            case last_one:
                player_.slow_down_fast();
                if (strikes_now()) it.sprite.speed = 8;
                if (it.flags.has_struck && it.timer == 0) {
                    around().stop(4);
                    it.timer = 1;
                    it.does[box] = 0;
                    player_.shake(3);
                }
                if (it.flags.ended) end();
                return;
            default: return;
        }
    }

private:
    static constexpr int sound = 302;
    void blow() {
        constexpr int strike_number = 40;
        strike_with(strike_number, true);
        me().push_x[box] = 0;
        player_.play(sound);
    }
    void begin_last_one() {
        constexpr int strike_number = 41;
        PlayerState& it = me();
        it.sprite.speed = 48;
        it.timer = 0;
        look(48);
        strike_with(strike_number, false);
        push_with(it.push_x[box] + 0x220, it.push_y[box] - 0x100);
        stop_both_shortly();
        add_to_strike(strikes::hard | strikes::flings_at_others);
        player_.play(sound);
    }
    void end() {
        PlayerState& it = me();
        it.speed.x = 0;
        it.flags.dashes = it.more().sends = false;
        stand();
    }
};

// Nam: hangs far above the level and comes down with all his weight
class FallsFromHigh final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { hangs = 22, falls = 23, gets_up = 24 };
        constexpr int longest = 24, strongest = 80, sound = 306;
        PlayerState& it = me();
        player_.slow_down();
        if (it.contact.ground) {
            fall_as_usual();
            player_.touch_down();
            player_.shake(2);
            return stand();
        }
        switch (action()) {
            case hangs:
                if (is(0xc0)) {
                    it.speed.y = 0x200;
                    it.gravity = 64;
                    it.fastest_fall = 0x700;
                    player_.play(sound);
                }
                if (!it.flags.ended) break;
                look(falls);
                it.flags.repeats = true;
                break;
            case falls:
                it.extra_power[box] = in_16_bits(std::min(it.extra_power[box] + 1, strongest));
                if (!player_.held(key::strike)) it.steps_in_act = 1;
                if (++it.count <= longest || it.steps_in_act == 0) break;
                look(gets_up);
                it.flags.repeats = false;
                fall_as_usual();
                break;
            case gets_up:
                if (it.flags.ended) return player_.start(Act::fall);
                break;
            default: break;
        }
        player_.charge();
        if (it.flags.has_struck) shock(it.timer, {.stop = 4});
    }

private:
    void fall_as_usual() {
        me().gravity = in_16_bits(player_.sheet().speeds.gravity);
        me().fastest_fall = in_16_bits(player_.sheet().speeds.fall);
    }
};

// Tao Pai Pai
class TwoKicks final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        constexpr int strike_number = 2;
        PlayerState& it = me();
        player_.slow_down();
        if (it.flags.ended) return stand();
        if (it.flags.has_struck) {
            if (it.count == 0) {
                around().stop(2);
                player_.shake(1);
            }
            it.count = 1;
        }
        if (it.timer == 0) {
            if (is(0x110)) {
                it.timer = 1;
                strike_with(strike_number, false);
                push_with(0x220, -0x1c0);
                more_power(6);
            }
        } else if (it.steps_in_act == 0 && it.flags.has_struck) {
            it.steps_in_act = 1;
            around().stop(4);
            player_.shake(2);
        }
        player_.charge();
        if (it.count != 0) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

constexpr MoveKind kinds[]{
    {"blinding_light", make_move<BlindingLight>}, {"skidding_blow", make_move<SkiddingBlow>}, {"wave_of_guard", make_move<WaveOfGuard>},
    {"rushing_blows", make_move<RushingBlows>}, {"falls_from_high", make_move<FallsFromHigh>}, {"two_kicks", make_move<TwoKicks>},
};

}  // namespace

MakesMove fighters_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
