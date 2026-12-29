// The blows of Goku, some of which others have too.
#include "Game/Player/Moves/Kinds.hpp"

#include <cstdlib>

namespace game {
namespace {

// Up from the ground, or once more in the air
class RisingBlow final : public PlainBlow {
public:
    using PlainBlow::PlainBlow;
    void begin() override {
        constexpr int weaker_one = 4;
        PlayerState& it = me();
        const PlayerSheet::Speeds& speeds = player_.sheet().speeds;
        const bool just_jumped = player_.does(Act::rise_on_pole) || it.speed.y <= speeds.jump + 128;
        const bool is_strong = just_jumped && (!player_.does(Act::high_jump) || it.speed.y <= speeds.high_jump + 48);
        PlayerMove::begin();
        it.contact.ground = false;
        if (is_strong) return;
        player_.hit_with(weaker_one);
        if (it.character != 0) it.push_x[box] = 0;
    }
};

class WalkingBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        PlayerState& it = me();
        if (is(0)) it.speed.x = static_cast<std::int16_t>(it.ahead(0x100));
        if (it.age >= 0x60) it.speed.x = 0;
        if (it.flags.ended) return stand();
        if ((it.age > 0xa0 && it.flags.has_struck) || it.age > 0x100) it.timer = 1;
        player_.charge();
        if (it.timer != 0) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

// Whom it hits can be caught, for his follow-up
class CatchingBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { swings = 19, holds_out = 20, draws_back = 21 };
        constexpr int longest = 15;
        PlayerState& it = me();
        player_.slow_down();
        player_.charge();
        switch (action()) {
            case swings:
                if (!it.flags.ended) return;
                look(holds_out);
                return powers().catch_somebody();
            case holds_out:
                if (it.count != 0 && player_.jumps()) return;
                if (++it.timer > longest) return look(draws_back);
                if (it.count != 0 && ((it.strike_ups != 0 && player_.strikes()) || player_.lets_wave_go())) return;
                if (it.timer > 1) it.count = 1;
                return;
            case draws_back:
                if (it.count != 0 && goes_on_with({Next::jump, Next::wave})) return;
                if (it.flags.ended) stand();
                return;
            default: return;
        }
    }
};

class LastBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().more().is_busy = true;
        constexpr int first = 1, second = 2;  // that he has found
        if (me().strike_ups == first) look(with_first);
        if (me().strike_ups == second) look(with_second);
    }
    void step() override {
        PlayerState& it = me();
        player_.slow_down();
        if (it.flags.ended) {
            if (action() == draws_back) {
                it.more().is_busy = false;
                return stand();
            }
            look(draws_back);
        }
        player_.charge();
    }

private:
    enum : std::int16_t { draws_back = 21, with_first = 22, with_second = 24 };
};

class FollowUp final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().flags.no_hits = true;
        me().more().is_busy = true;
    }
    void step() override {
        enum : std::int16_t { whirls = 25, comes_back = 26 };
        constexpr int longest = 6;
        PlayerState& it = me();
        player_.slow_down();
        if (!it.flags.ended) return;
        if (action() == whirls) {
            if (++it.timer > longest) look(comes_back);
        } else if (action() == comes_back) {
            it.flags.no_hits = false;
            it.more().is_busy = false;
            stand();
        }
    }
};

class ManyBlows final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr std::array<std::int16_t, 4> rounds{3, 5, 6, 8};  // the more he has learned
        PlayerMove::begin();
        me().timer = rounds.at(std::min<std::size_t>(me().strike_ups, rounds.size() - 1));
    }
    void step() override {
        enum : std::int16_t { begins = 28, strikes = 29, ends = 30 };
        constexpr int cry_of_effort = 300, blow = 307;
        PlayerState& it = me();
        player_.slow_down();
        player_.charge();
        switch (action()) {
            case begins:
                if (!it.flags.ended) break;
                look(strikes);
                it.flags.repeats = true;
                player_.play(cry_of_effort);
                break;
            case strikes:
                if ((it.age & 0xf0) == 0) {
                    --it.timer;
                    player_.play(blow);
                    it.count = 1;
                    it.flags.has_struck = false;
                }
                if ((it.count != 0 && !player_.held(key::strike)) || it.timer == 0) {
                    look(ends);
                    it.flags.repeats = false;
                }
                break;
            case ends:
                if (player_.lets_wave_go()) return;
                if (it.flags.ended) return stand();
                break;
            default: break;
        }
        stay_on_ground();
    }
};

// Down from the air
class Dive final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { swings_back = 36, dives = 37, gets_up = 38 };
        PlayerState& it = me();
        if (it.contact.ground) {
            float_no_more();
            player_.touch_down();
            return stand();
        }
        switch (action()) {
            case swings_back:
                player_.slow_down();
                if (!it.flags.ended) break;
                it.flags.never_falls = it.flags.repeats = true;
                look(dives);
                player_.play(number_in_plan("sound"));
                it.set_speed(it.ahead(element_in_plan("speed", 0)), element_in_plan("speed", 1));
                it.sprite.speed = 16;
                break;
            case dives:
                ++it.timer;
                if (!is_over()) break;
                look(gets_up);
                float_no_more();
                it.flags.falls = true;
                it.flags.repeats = false;
                if (hops_back()) it.set_speed(it.ahead(element_in_plan("hops_back", 0)), element_in_plan("hops_back", 1));
                break;
            case gets_up:
                if (it.flags.ended) return player_.start(Act::fall);
                break;
            default: break;
        }
        player_.charge();
        if (!it.flags.has_struck) return;
        if (const engine::Json* const jump = plan().more.find("jumps_with"))
            begin_other(jump->text().c_str());
        else
            goes_on_with(plan().next);
    }

private:
    bool hops_back() const { return plan().more.find("hops_back") != nullptr; }
    void float_no_more() {
        if (!me().more().rides_cloud) me().flags.never_falls = false;
    }
    bool is_over() {
        const bool long_enough = me().timer > number_in_plan("steps") && !(plan().more["held"].yes() && player_.held(key::strike));
        return long_enough || (hops_back() && me().flags.has_struck);
    }
};

class RunningBlow final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().timer = static_cast<std::int16_t>(number_in_plan("steps"));
    }
    void step() override {
        enum : std::int16_t { swings = 31, slides = 32, brakes = 33, gets_up = 34 };
        constexpr int shortest = 8;
        PlayerState& it = me();
        stay_on_ground();
        switch (action()) {
            case swings:
                if (!it.flags.ended) break;
                look(slides);
                it.flags.repeats = true;
                break;
            case slides:
                if (plan().more.find("slows_down") != nullptr) player_.slow_down_fast();
                if (plan().more.find("as_long_as_held") != nullptr) {
                    if (!player_.held(key::strike)) it.steps_in_act = 1;
                    if (++it.charged_cells > shortest && it.steps_in_act != 0) it.timer = 0;
                }
                if (--it.timer > 0) break;
                look(brakes);
                it.flags.repeats = false;
                break;
            case brakes:
            case gets_up:
                player_.slow_down_fast();
                if (!it.contact.ground) return player_.start(Act::fall);
                if (!it.flags.ended) break;
                if (action() == gets_up) return stand();
                look(gets_up);
                break;
            default: break;
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

// What some do when they come down, before they can walk again
class Slide final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        if (jumps_always()) me().sprite.speed = 24;
    }
    void step() override {
        constexpr int most_jumps = 2;
        PlayerState& it = me();
        player_.slow_down();
        if (!it.contact.ground) return player_.start(Act::fall);
        if ((jumps_always() || it.blows_in_air <= most_jumps) && player_.jumps(Player::From::anywhere)) return;
        if (player_.strikes()) return;
        player_.charge();
        if (player_.lets_wave_go()) return;
        player_.hum();
        if (it.flags.ended) return stand();
        player_.looks_down();
    }

private:
    bool jumps_always() { return !player_.sheet().counts_jumps; }
};

constexpr MoveKind kinds[]{
    {"blow", make_move<PlainBlow>}, {"rising_blow", make_move<RisingBlow>}, {"walking_blow", make_move<WalkingBlow>}, {"catching_blow", make_move<CatchingBlow>},
    {"last_blow", make_move<LastBlow>}, {"follow_up", make_move<FollowUp>}, {"many_blows", make_move<ManyBlows>}, {"dive", make_move<Dive>},
    {"running_blow", make_move<RunningBlow>}, {"slide", make_move<Slide>},
};

}  // namespace

MakesMove common_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
