// Moves of the bear thief, the bandit, the wolf, the ninja and of those who serve the Red Ribbon.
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

constexpr engine::AnimationName smoke{69, 2};
constexpr int swishes = 301, swishes_deeply = 306, leaps = 502;

// The bear thief
class Sword final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { raises = 18, swings = 19, lowers = 20 };
        PlayerState& it = me();
        player_.slow_down();
        switch (action()) {
            case raises:
                if (it.flags.ended) look(swings);
                break;
            case swings:
                if (is(16)) player_.play(swishes_deeply);
                if (it.flags.ended) look(lowers);
                break;
            case lowers:
                if (it.age > 0x7f || it.flags.ended) return stand();
                break;
            default: break;
        }
        if (strikes_now()) it.timer = 1;
        player_.charge();
        if (it.timer == 0) return;
        if (player_.can(PlayerSheet::guards) && player_.held(key::guard)) return player_.start(Act::guard);
        player_.lets_wave_go();
    }
};

class SwordIntoGround final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        it.count = in_16_bits(player_.take_charge());
        more_power(element_in_plan("power_by_charge", static_cast<std::size_t>(it.count >= 0 && it.count < 3 ? it.count : 3)));
    }
    void step() override {
        enum : std::int16_t { swings = 46, pulls_out = 47 };
        PlayerState& it = me();
        player_.slow_down();
        if (action() != swings) {
            if (it.flags.ended) stand();
            return;
        }
        if (is(0x80)) player_.play(leaps);
        if (is(0x180)) strike_ground();
        if (it.flags.ended) look(pulls_out);
    }

private:
    void strike_ground() {
        constexpr int bursts = 609;
        PlayerState& it = me();
        player_.puff({24, 25}, smoke, {0, 112}, {0, -17});
        player_.puff({32, 27}, smoke, {0, 128}, {0, -18});
        player_.puff({38, 23}, smoke, {0, 144}, {0, -19});
        player_.puff({46, 21}, smoke, {0, 112}, {0, -16});
        if (it.count == 3) player_.shake(4);
        if (it.count == 3 || it.count == 2) around().make(std::make_unique<SwordWave>(around(), &it));
        if (it.count >= 1 && it.count <= 3) {
            for (const int x : {42, 38, 24}) debris(around(), it, {x, 23}, Debris::Kind::any_of_three, Debris::Start::flies_up);
            player_.shake(3);
        }
        if (it.count == 0) player_.shake(2);
        player_.play(bursts);
        it.more().sends = false;
    }
};

// The metal man: stronger if the button is held
class HeavyBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr int from_a_run = 12;  // steps that he has already waited
        const bool ran = me().flags.dashes;
        PlayerMove::begin();
        if (ran) me().count = from_a_run;
        me().flags.dashes = false;
    }
    void step() override {
        enum : std::int16_t { raises = 18, strikes = 19 };
        PlayerState& it = me();
        player_.slow_down();
        if (action() == raises) {
            wait();
            if (it.flags.ended && it.steps_in_act != 0) {
                look(strikes);
                player_.play(swishes);
            }
        } else if (action() == strikes) {
            if (is(0x70)) hit_ground();
            if (it.age > 0xff || it.flags.ended) {
                it.more().sends = false;
                return stand();
            }
        }
        if (strikes_now()) it.timer = 1;
        player_.charge();
        if (it.timer != 0) player_.lets_wave_go();
    }

private:
    void wait() {
        constexpr int strong = 34, longest = 128, sound = 801;
        PlayerState& it = me();
        if (!player_.held(key::strike)) it.steps_in_act = 1;
        if (it.steps_in_act != 0) return;
        player_.turn_by_buttons();
        if (++it.count == strong) {
            it.extra_power[box] = in_16_bits(it.extra_power[box] * 2 + 36);
            player_.flash("player-3");
            player_.play(sound);
        }
        if (it.count == longest) it.steps_in_act = 1;
    }
    void hit_ground() {
        constexpr int bursts = 609;
        PlayerState& it = me();
        player_.play(bursts);
        player_.shake(3);
        it.flags.looks_left = !it.flags.looks_left;
        player_.dust(-32, it.bottom);
        it.flags.looks_left = !it.flags.looks_left;
        debris(around(), it, {32, it.bottom}, Debris::Kind::any_of_three, Debris::Start::flies_up);
    }
};

class Rockets final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().count = in_16_bits(player_.take_charge());
    }
    void step() override {
        enum : std::int16_t { aims = 20, lowers = 21 };
        PlayerState& it = me();
        player_.slow_down();
        if (!it.flags.ended) return;
        if (action() != aims) return stand();
        constexpr int strike = 52;
        constexpr Body::Pair from{8, 8};
        look(lowers);
        it.more().sends = false;
        switch (it.count) {
            case 0: return send_rocket(from, 0x200, 64, strike);
            case 1: return send_rocket(from, 0x600, 64, strike);
            case 2: send_missile(from, 0x280, 3, 8, 60, 64, strike); return;
            default: send_missile(from, 0x480, 3, 12, 45, 128, strike); return;
        }
    }
};

// The ninja
class FallingBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { falls = 15, sticks_in_ground = 16 };
        PlayerState& it = me();
        if (it.flags.has_struck && goes_on_with({Next::jump, Next::strike, Next::wave})) return;
        if (action() == sticks_in_ground) {
            stay_on_ground();
            if (it.flags.ended) return stand();
        } else {
            if (it.contact.ground) {
                look(sticks_in_ground);
                player_.touch_down();
                player_.shake(2);
                it.sprite.speed = 32;
            }
            if ((++it.timer & 3) == 0) it.flags.has_struck = false;
        }
        player_.charge();
    }
};

class ThrowsBlades : public PlayerMove {
public:
    using PlayerMove::PlayerMove;

protected:
    void throw_one(ThrownBlade::Kind kind, Body::Pair from) { around().make(std::make_unique<ThrownBlade>(around(), me(), kind, from)); }
};

class ThrowInAir final : public ThrowsBlades {
public:
    using ThrowsBlades::ThrowsBlades;
    void step() override {
        constexpr int longest = 8;
        PlayerState& it = me();
        if (it.contact.ground) {
            player_.touch_down();
            return stand();
        }
        if (it.flags.ended && ++it.count > longest) return player_.start(Act::fall);
        // Three knives, then a star, and so on
        if ((it.blows_in_air & 1) != 0) {
            if (is(0x20)) throw_one(ThrownBlade::Kind::star, {0, 0});
        } else {
            for (const int i : {0, 1, 2})
                if (is(0x20 + i * 16)) throw_one(ThrownBlade::Kind::knife, {-4 * i, 4 * i});
        }
        player_.charge();
        if (it.age >= 0x60) goes_on_with({Next::jump, Next::strike, Next::wave});
    }
};

class Throw final : public ThrowsBlades {
public:
    using ThrowsBlades::ThrowsBlades;
    void step() override {
        PlayerState& it = me();
        if (it.flags.ended) {
            it.flags.dashes = false;
            return stand();
        }
        if ((it.blows_on_ground & 1) != 0) {
            if (is(0xd0)) throw_one(ThrownBlade::Kind::star, {24, 0});
        } else if (is(0xd0) || is(0xf0) || is(0x110)) {
            throw_one(ThrownBlade::Kind::knife, {24, 0});
        }
        player_.charge();
        if (is(0x120)) it.sprite.speed = 2;
        if (it.age > 0x13f) it.sprite.speed = 16;
        if (it.age >= 0x120 && goes_on_with({Next::strike, Next::wave})) return;
        if (it.age >= 0x150 && (player_.jumps() || player_.dashes_again())) return;
        player_.remember_direction();
    }
};

class ThrowLargeBlade final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().blows_on_ground = 1;
    }
    void step() override {
        constexpr int longest = 4, strongest = 2;
        PlayerState& it = me();
        if (it.flags.ended && ++it.count > longest) {
            it.flags.dashes = false;
            return stand();
        }
        if (is(0xf0)) around().make(std::make_unique<ReturningBlade>(around(), it, it.charged_cells));
        if (is(0x110)) it.sprite.speed = 2;
        if (it.age > 0x15f) it.sprite.speed = 16;
        if (it.age > 0x11f) {
            if (it.charged_cells > strongest && player_.strikes()) return;
            if (it.age > 0x14f && (player_.jumps() || player_.dashes_again())) return;
        }
        player_.remember_direction();
    }
};

// The bandit
class Sabre final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().charged_cells = 1;
    }
    void step() override {
        enum : std::int16_t { draws = 15, strikes = 16, strikes_in_air = 17 };
        PlayerState& it = me();
        player_.slow_down();
        if (lands(Lands::like_heavy_ones)) return stand();
        if (action() == draws) {
            if (it.flags.ended) {
                it.sprite.speed = 16;
                look(strikes);
            }
        } else {
            if (action() == strikes && is(0xc0)) player_.play(leaps);
            if (strikes_now()) it.sprite.speed = 16;
            if (it.flags.ended) return stand();
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

class SabreLeap final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { draws = 15, strikes = 16, strikes_in_air = 17 };
        PlayerState& it = me();
        lands();
        switch (action()) {
            case draws:
                if (!it.flags.ended) break;
                it.sprite.speed = 16;
                look(strikes);
                break;
            case strikes:
                if (is(0xc0)) {
                    player_.play(leaps);
                    it.set_speed(it.ahead(0x280), -0x280);
                    it.flags.falls = true;
                }
                if (it.age > 0x17f) player_.slow_down();
                if (it.flags.ended) return stand();
                break;
            case strikes_in_air:
                if (it.age > 0xbf) player_.slow_down();
                if (strikes_now()) it.sprite.speed = 16;
                if (it.flags.ended) return stand();
                break;
            default: break;
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

// The soldier and the imp: three looks, one after the other
class Knife final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        PlayerState& it = me();
        const int first = element_in_plan("looks", 0), last = element_in_plan("looks", 1);
        player_.slow_down();
        lands();
        if (it.flags.ended) {
            if (action() == last) return stand();
            look(action() + 1);
            if (action() == last) return;
            if (action() == first + 1) it.sprite.speed = 16;
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

// The soldier
class ThrowsGrenade final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { draws = 18, throws = 19, lowers = 20 };
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (action() == throws && is(0x80)) around().make(std::make_unique<Grenade>(around(), it, Body::Pair{30, 4}));
        if (!it.flags.ended) return;
        if (action() == lowers) return stand();
        if (action() == draws) it.sprite.speed = 16;
        look(action() + 1);
    }
};

class ManyShots final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        if (it.charged_cells >= 0 && it.charged_cells <= 3) it.steps_in_act = static_cast<std::int8_t>(it.charged_cells * 2);
        if (it.charged_cells >= 1 && it.charged_cells <= 3) it.flags.repeats = true;
        it.blows_on_ground = 0;
    }
    void step() override {
        constexpr int strike = 34;
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (action() == plan().look) {
            if (is(16)) {
                shoot({30, 4}, {0x400, 0}, {32, 0}, strike);
                it.timer = 1;
            }
            if (it.flags.ended) {
                if (it.steps_in_act == 0) return stand();
                if (--it.steps_in_act == 0) it.flags.repeats = false;
                return;
            }
        }
        if (it.timer != 0) goes_on_with({Next::strike, Next::jump});
    }
};

class WolfsLeap final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().charged_cells = 1;
        if (plan().look == flies) leap();
    }
    void step() override {
        constexpr int longest = 24;
        PlayerState& it = me();
        lands();
        if (action() == flies) {
            if (++it.timer > longest) return stand();
        } else {
            player_.slow_down();
            if (it.flags.ended) {
                it.sprite.speed = 16;
                look(flies);
                leap();
            }
        }
        if (it.flags.has_struck) player_.jumps();
    }

private:
    static constexpr int flies = 20;
    void leap() {
        PlayerState& it = me();
        it.speed.x = in_16_bits(it.ahead(it.flags.dashes ? 0x420 : 0x300));
        it.flags.repeats = true;
    }
};

constexpr MoveKind kinds[]{
    {"sword", make_move<Sword>}, {"sword_wave", make_move<SwordIntoGround>}, {"heavy_blow", make_move<HeavyBlow>}, {"rockets", make_move<Rockets>},
    {"falling_blow", make_move<FallingBlow>}, {"throw_in_air", make_move<ThrowInAir>}, {"throw", make_move<Throw>},
    {"throw_large_blade", make_move<ThrowLargeBlade>}, {"sabre", make_move<Sabre>}, {"sabre_leap", make_move<SabreLeap>}, {"knife", make_move<Knife>},
    {"throws_grenade", make_move<ThrowsGrenade>}, {"many_shots", make_move<ManyShots>}, {"wolfs_leap", make_move<WolfsLeap>},
};

}  // namespace

MakesMove soldiers_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
