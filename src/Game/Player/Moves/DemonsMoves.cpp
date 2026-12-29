// Moves of the demons and of those who fly.
#include "Game/Player/Moves/Kinds.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/Demons/BigDemon.hpp"
#include "Game/Enemies/RedRibbon/BluePowers.hpp"
#include "Game/Enemies/Demons/MouthRay.hpp"
#include "Game/Things/Hits.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int swishes = 301;
constexpr engine::AnimationName cloud_of_smoke{73, 0};

// The bat
class Bites final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        constexpr int longest = 20;
        PlayerState& it = me();
        player_.hover();
        if (action() == plan().look && it.flags.ended) {
            it.does[box] = 0;
            if (++it.timer > longest) return stand();
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::wave});
    }
};

class FliesThrough final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { is_gone = 0, comes_back = 18, flies = 19, vanishes = 20 };
        constexpr int gone_for = 4;
        PlayerState& it = me();
        slow_up_and_down();
        stay_on_ground();
        switch (action()) {
            case is_gone:
                if (++it.timer <= gone_for) break;
                it.timer = 0;
                look(comes_back);
                it.sprite.speed = 32;
                break;
            case comes_back:
                if (!it.flags.ended) break;
                look(flies);
                it.flags.repeats = true;
                it.speed.x = in_16_bits(it.ahead(0x300));
                it.sprite.speed = 16;
                break;
            case flies: fly(vanishes); break;
            case vanishes:
                player_.slow_down();
                slow_up_and_down();
                if (is(64)) {
                    flash(around(), &it, cloud_of_smoke);
                    it.speed = {};
                }
                if (!it.flags.ended) break;
                it.more().sends = false;
                return stand();
            default: break;
        }
        player_.charge();
        if (it.flags.has_struck) player_.lets_wave_go();
    }

private:
    void slow_up_and_down() { me().speed.y = in_16_bits(slowed(me().speed.y, player_.sheet().speeds.brake)); }
    void go(int by) {
        const int most = player_.sheet().speeds.run;
        me().speed.y = in_16_bits(by > 0 ? std::min(me().speed.y + by, most) : std::max(me().speed.y + by, -most));
    }
    void fly(int then) {
        constexpr int shortest = 24, longest = 60;
        PlayerState& it = me();
        ++it.count;
        const int step = player_.sheet().speeds.run_step;
        if (player_.held(key::up)) {
            it.flags.falls = true;
            go(-step);
            if (it.contact.ceiling) it.speed.y = 0;
        }
        if (player_.held(key::down)) {
            go(step);
            stay_on_ground();
        }
        if (!player_.held(key::up | key::down)) slow_up_and_down();
        if ((it.count & 7) == 0) it.flags.has_struck = false;
        ++it.timer;
        if ((it.timer > shortest && !player_.held(key::jump)) || it.timer > longest) {
            look(then);
            it.flags.repeats = false;
        }
    }
};

class BatsLaser final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { is_gone = 0, sends = 46, flies_on = 47 };
        constexpr int gone_for = 4, free_for = 32, longest = 36;
        PlayerState& it = me();
        stay_on_ground();
        switch (action()) {
            case is_gone:
                if (++it.timer <= gone_for) return;
                it.timer = 0;
                look(sends);
                it.flags.repeats = false;
                return;
            case sends:
                if (is(16)) powers().send_bats_laser(it.charged_cells);
                if (!it.flags.ended) return;
                look(flies_on);
                it.timer = 0;
                it.flags.repeats = true;
                return;
            case flies_on:
                if (it.timer < free_for) player_.hover_sideways();
                if (it.timer == free_for) {
                    flash(around(), &it, cloud_of_smoke);
                    it.speed = {};
                }
                if (++it.timer <= longest) return;
                it.more().sends = false;
                return stand();
            default: return;
        }
    }
};

// The devil
class Trident final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().charged_cells = 1;
    }
    void step() override {
        enum : std::int16_t { raises = 15, strikes = 16 };
        PlayerState& it = me();
        player_.slow_down();
        if (action() == raises) {
            if (it.flags.ended) {
                it.sprite.speed = 16;
                look(strikes);
            }
        } else if (action() == strikes) {
            // The second blow only comes if the button was pressed again
            if (player_.pressed(key::strike)) it.timer = 1;
            if (is(0x80) && it.timer == 0) return stand();
            if (is(0xd0)) strike_again();
            if (it.flags.ended) return stand();
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::jump, Next::wave});
    }

private:
    void strike_again() {
        constexpr int strike_number = 82;
        strike_with(strike_number, false);
        stop_both_shortly();
        add_to_strike(strikes::hard);
        push_with(0x200, -0x200);
        more_power(18);
        player_.play(swishes);
    }
};

// From the ground his ray, from the air a beam
class DevilsBeam final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override { me().contact.ground ? begin_other("ray") : PlayerMove::begin(); }
    void step() override {
        constexpr int waits = 8;
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (action() != plan().look) return;
        if (is(64)) {
            const ThingState* const beam = powers().send_devils_beam(it.charged_cells);
            it.owner = beam == nullptr ? ThingName::nobody : around().name_of(*beam);
        }
        if (it.flags.ended && it.owner == ThingName::nobody && ++it.timer > waits) stand();
    }
};

class DevilsRay final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        const int charge = (it.charging >> 8) - 1;
        if (it.energy >= all_of_it) {
            it.charged_cells = static_cast<std::int8_t>(charge);
            if (it.charged_cells > 2) {
                it.energy = 0;
                it.charging = std::min<std::int16_t>(it.charging, 0);
            }
        } else {
            it.charged_cells = 0;
        }
        it.charging = it.free_charge;
    }
    void step() override {
        enum : std::int16_t { stoops = 49, gathers = 50, points = 51, sends = 52, gets_up = 53 };
        constexpr int trembles = 310, sound = 414, stoops_for = 4, gathers_in_vain = 24, gathers_for = 140, sends_for = 40;
        PlayerState& it = me();
        stay_on_ground();
        switch (action()) {
            case stoops:
                if (++it.timer <= stoops_for) return;
                it.timer = 0;
                look(gathers);
                it.flags.repeats = true;
                return;
            case gathers:
                if ((it.timer & 7) == 0) {
                    player_.play(trembles);
                    player_.shake(1);
                }
                if (it.charged_cells <= 2 && ++it.timer > gathers_in_vain) return go_on(gets_up);
                if (++it.timer > gathers_for) go_on(points);
                return;
            case points:
                if (!it.flags.ended) return;
                look(sends);
                it.flags.repeats = true;
                if (const ThingState* const ray = powers().send_devils_ray(); ray != nullptr)
                    keep(ray);
                else
                    it.owner = ThingName::nobody;
                player_.play(sound);
                return;
            case sends:
                if ((it.timer & 7) == 0) player_.shake(3);
                if (++it.timer > sends_for && it.owner == ThingName::nobody) go_on(gets_up);
                return;
            case gets_up:
                if (++it.timer > stoops_for) stand();
                return;
            default: return;
        }
    }

private:
    static constexpr int all_of_it = 0x400;
    void go_on(int then) {
        me().timer = 0;
        look(then);
        me().flags.repeats = false;
    }
};

// The winged demon
class Claws final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        PlayerState& it = me();
        player_.slow_down_flying();
        stay_on_ground();
        if (it.flags.ended) {
            if (action() != plan().look) return stand();
            it.sprite.speed = 16;
            look(action() + 1);
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

class FliesAhead final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().flags.repeats = true;
    }
    void step() override {
        enum : std::int16_t { flies = 23, brakes = 24 };
        constexpr int shortest = 10, longest = 32, brakes_for = 6;
        PlayerState& it = me();
        stay_on_ground();
        if (action() == flies) {
            ++it.timer;
            if ((it.timer > shortest && !player_.held(key::strike)) || it.timer > longest) {
                it.sprite.speed = 16;
                look(brakes);
                it.timer = 0;
                it.flags.repeats = false;
            }
        } else if (action() == brakes) {
            player_.slow_down(player_.sheet().speeds.brake * 4);
            if (++it.timer > brakes_for) return stand();
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }
};

// Vanishes, and is where the one is whom he has hit before
class AppearsBehind final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { vanishes = 18, appears = 19, strikes = 21, comes_to_rest = 22 };
        constexpr int rests_for = 6;
        PlayerState& it = me();
        player_.slow_down_flying();
        stay_on_ground();
        switch (action()) {
            case vanishes:
                if (it.flags.ended) go_to_him(appears);
                break;
            case appears:
                if (!it.flags.ended) break;
                look(strikes);
                player_.play(swishes);
                it.sprite.speed = 32;
                break;
            case strikes:
                if (!it.flags.ended) break;
                it.more().sends = false;
                look(comes_to_rest);
                it.sprite.speed = 16;
                return;
            case comes_to_rest:
                if (++it.timer > rests_for) return stand();
                break;
            default: break;
        }
        player_.charge();
        if (!it.flags.has_struck) return;
        shock(it.count, {.stop = 4, .shake = 2});
        player_.lets_wave_go();
    }

private:
    void go_to_him(int then) {
        constexpr int near_x = 0x800, near_y = 0x500, fast = 0x800, longest = 32, shortest = 6;
        PlayerState& it = me();
        if (it.timer == 0) {
            player_.be_safe();
            it.flags.hidden = true;
            it.more().sends = true;
        }
        it.speed = {};
        if (const ThingState* const him = around().find(it.target); him != nullptr) {
            const bool wall_left = it.flags.looks_left ? it.contact.wall_ahead : it.contact.wall_behind;
            const bool wall_right = it.flags.looks_left ? it.contact.wall_behind : it.contact.wall_ahead;
            if (him->place.x + near_x < it.place.x)
                it.speed.x = in_16_bits(wall_left ? 0 : -fast);
            else if (him->place.x - near_x > it.place.x)
                it.speed.x = in_16_bits(wall_right ? 0 : fast);
            if (him->place.y + near_y < it.place.y)
                it.speed.y = in_16_bits(it.contact.ceiling ? 0 : -fast);
            else if (him->place.y - near_y > it.place.y)
                it.speed.y = in_16_bits(it.contact.ground ? 0 : fast);
        }
        ++it.timer;
        if (it.timer <= longest && (it.speed.x != 0 || it.timer <= shortest)) return;
        look(then);
        it.flags.hidden = false;
        player_.be_touchable();
        it.speed = {};
    }
};

class RayFromMouth final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { sends = 46, rests = 47 };
        constexpr int rests_for = 6;
        PlayerState& it = me();
        stay_on_ground();
        if (action() == sends) {
            if (is(16)) around().make(std::make_unique<MouthRay>(around(), it, it.charged_cells & 0xff, Body::Pair{4, -2}));
            if (!it.flags.ended) return;
            look(rests);
            it.timer = 0;
        } else if (action() == rests && ++it.timer > rests_for) {
            it.more().sends = false;
            stand();
        }
    }
};

// The big demon
class StrongArm final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        if (me().flags.hidden) player_.play(number_in_plan("appears_with"));
        PlayerMove::begin();
        me().charged_cells = 1;
    }
    void step() override {
        enum : std::int16_t { raises = 15, swings = 16, lowers = 17 };
        constexpr int longest = 8;
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (it.flags.ended) {
            if (action() == lowers) return stand();
            if (action() == raises) {
                it.sprite.speed = 16;
                look(swings);
            } else {
                it.charged_cells = 0;
                if (++it.timer > longest) look(lowers);
            }
        }
        player_.charge();
        if (!it.flags.has_struck || player_.strikes()) return;
        if ((it.pressed & key::sideways) != 0) return player_.start(Act::rush);
        goes_on_with({Next::jump, Next::wave});
    }
};

class SendsLightning final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        if (it.charged_cells != 2 && it.charged_cells != 3) return;
        it.flags.repeats = true;
        it.steps_in_act = it.charged_cells == 2 ? 2 : 5;
    }
    void step() override {
        enum : std::int16_t { sends = 46, lowers = 47 };
        constexpr int longest = 16, strike = 122;
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (action() == sends) {
            if (is(48))
                around().make(std::make_unique<SteeredLightning>(around(), it, SteeredLightning::Plan{.from = {36, 4}, .speed = {0x600, 0}, .charge = it.charged_cells & 0xff, .strike = strike}));
            if (!it.flags.ended) return;
            if (it.steps_in_act != 0) {
                if (--it.steps_in_act == 0) it.flags.repeats = false;
            } else if (++it.timer > longest) {
                look(lowers);
            }
        } else if (action() == lowers && it.flags.ended) {
            stand();
        }
    }
};

constexpr MoveKind kinds[]{
    {"bites", make_move<Bites>}, {"flies_through", make_move<FliesThrough>}, {"bats_laser", make_move<BatsLaser>}, {"trident", make_move<Trident>},
    {"devils_beam", make_move<DevilsBeam>}, {"devils_ray", make_move<DevilsRay>}, {"claws", make_move<Claws>}, {"flies_ahead", make_move<FliesAhead>},
    {"appears_behind", make_move<AppearsBehind>}, {"ray_from_mouth", make_move<RayFromMouth>}, {"strong_arm", make_move<StrongArm>},
    {"sends_lightning", make_move<SendsLightning>},
};

}  // namespace

MakesMove demons_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
