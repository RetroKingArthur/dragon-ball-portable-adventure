// Moves of Pilaf's machines: the round robot, the walker and the battle jacket.
#include "Game/Player/Moves/Kinds.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/Pictures/ThingSprite.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

// The round robot
class GrabbingArm final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().steps_in_act = static_cast<std::int8_t>(me().charged_cells >> 1);
        me().timer = 2;
    }
    void step() override {
        enum : std::int16_t { aims = 19, reaches = 20, has_somebody = 21, squeezes = 22, reaches_nobody = 23, draws_back = 24 };
        constexpr int sound = 413;
        PlayerState& it = me();
        player_.slow_down();
        switch (action()) {
            case aims:
                if (!it.flags.ended) break;
                look(reaches);
                player_.play(sound);
                powers().grab_with_arm(it.charged_cells);
                break;
            case reaches:
                if (it.more().can_catch) {
                    look(has_somebody);
                    it.flags.picture_was_lost = true;
                    it.more().is_busy = true;
                    it.flags.no_hits = true;
                    if (it.steps_in_act != 0) it.flags.repeats = true;
                    return;
                }
                if (it.flags.ended) {
                    it.flags.repeats = true;
                    return look(reaches_nobody);
                }
                break;
            case has_somebody:
                if (it.flags.ended) look(squeezes);
                break;
            case squeezes: {
                const bool earlier = (it.charged_cells & 1) == 0 && it.steps_in_act == 0 && is(0x100);
                if (!earlier && !it.flags.ended) break;
                if (it.steps_in_act != 0) {
                    it.steps_in_act = 0;
                    it.flags.repeats = false;
                    return;
                }
                it.flags.no_hits = false;
                it.more().is_busy = false;
                return stand();
            }
            case reaches_nobody:
                if (!it.flags.ended || --it.timer != 0) break;
                it.flags.repeats = false;
                look(draws_back);
                break;
            case draws_back:
                if (it.flags.ended) return stand();
                break;
            default: break;
        }
        if (strikes_now()) it.timer = 1;
        player_.charge();
    }
};

class ThrowsStone final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().does[box] = 0;
        powers().lift_stone();
    }
    void step() override {
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        if (action() == plan().look && it.age >= 0xa0) {
            powers().throw_stone();
            it.more().sends = false;
            return stand();
        }
        player_.slow_down_fast();
    }
};

// The walker robot jumps with a rocket, and comes down hard
class BendsToJump final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        if (!me().contact.ground) return player_.start(Act::fall);
        if (me().flags.ended) return begin_other("glide");
        player_.charge();
        if (!player_.lets_wave_go()) player_.hum();
    }
};

class RocketJump final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr engine::AnimationName footprints{79, 2};
        constexpr int sound = 402;
        PlayerMove::begin();
        PlayerState& it = me();
        it.flags.repeats = true;
        it.more().sends = false;
        if (it.contact.ground) {
            player_.show_flash({it.place.x, it.place.y + (it.bottom + 5) * 256}, footprints);
            player_.play(sound);
        }
        if (it.more().rides_cloud) it.cloud_height = it.place.y;
        it.more().has_jumped_again = false;
    }
    void step() override {
        enum : std::int16_t { rises = 19, turns = 20 };
        constexpr int leaves_ground = 4, shortest = 8, slow = -0x120, thud = 403;
        PlayerState& it = me();
        ++it.count;
        if (it.timer <= leaves_ground) {
            ++it.timer;
        } else if (it.contact.ground) {
            it.speed.y = 0;
            player_.play(thud);
            player_.dust_at_feet();
            player_.shake(4);
            return begin_other("land");
        }
        player_.move_in_air();
        if (action() == turns) {
            if (it.flags.ended) return begin_other("fall");
        } else {
            if ((!player_.held(key::strike) && it.count > shortest) || it.contact.ceiling) it.speed.y = slow;
            if (it.speed.y >= slow) {
                look(turns);
                it.flags.repeats = it.flags.ended = false;
            }
        }
        player_.charge();
        if (!player_.lets_wave_go()) player_.hum();
    }
};

class FallsHard final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().flags.repeats = true;
        me().flags.hidden = false;
    }
    void step() override {
        constexpr int thud = 403;
        PlayerState& it = me();
        if (player_.falls_out()) return;
        if (it.speed.y >= 0 && it.contact.ground) {
            it.speed.y = 0;
            player_.dust_at_feet();
            player_.play(thud);
            player_.shake(4);
            return begin_other("land");
        }
        player_.move_in_air();
        player_.charge();
        if (!player_.lets_wave_go()) player_.hum();
    }
};

class LandsHard final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { gives_way = 21, stretches = 22 };
        PlayerState& it = me();
        player_.slow_down();
        if (!it.contact.ground) return player_.start(Act::fall);
        if (action() == gives_way) {
            if (it.flags.ended) look(stretches);
        } else if (action() == stretches) {
            if (player_.jumps(Player::From::anywhere)) return;
            if (it.flags.ended) return stand();
        }
        player_.charge();
        if (player_.lets_wave_go()) return;
        player_.hum();
        player_.looks_down();
    }
};

class LargeRocket final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { bends = 41, aims = 42, gets_up = 43 };
        constexpr int longest = 36, strike = 100;
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        switch (action()) {
            case bends:
                if (!it.flags.ended) break;
                it.age = 0;
                look(aims);
                it.sprite.speed = 32;
                it.timer = longest;
                break;
            case aims:
                --it.timer;
                if (it.steps_in_act == 0 && it.age >= 0x1c0) {
                    it.steps_in_act = 1;
                    it.sprite.speed = 16;
                    player_.shake(3);
                    send_rocket({8, 12}, 0x500, 64, strike);
                }
                if (it.timer >= 0) break;
                look(gets_up);
                it.flags.repeats = false;
                break;
            case gets_up:
                if (!it.flags.ended) break;
                it.more().sends = false;
                return stand();
            default: break;
        }
        player_.slow_down_fast();
    }
};

// The battle jacket
class SkidsHeavily final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        me().charged_cells = 1;
    }
    void step() override {
        enum : std::int16_t { leans = 15, slides = 16, gets_up = 17 };
        constexpr int longest = 8, fast = 0x40;
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        if (it.flags.ended) {
            if (action() == gets_up) return stand();
            if (action() == leans) {
                it.sprite.speed = 16;
                look(slides);
            } else {
                it.charged_cells = 0;
                if (++it.timer > longest) look(gets_up);
            }
        }
        player_.charge();
        if (it.flags.has_struck && goes_on_with({Next::strike, Next::jump, Next::wave})) return;
        if (it.charged_cells != 0)
            player_.drift();
        else
            player_.slow_down();
        if (slides_fast(fast)) player_.shake(1);
    }
};

// Flies away, comes back in front of everything and sends a missile that he steers
class HugeMissile final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        it.shake_y = 0;
        leave_level(true);
    }
    void step() override {
        enum : std::int16_t { rises = 8, comes_down = 10, sinks_in_front = 39, rises_in_front = 40, aims = 41, waits = 42, looks_up = 43 };
        constexpr int above_screen = -64, in_the_middle = 80, longest = 32;
        PlayerState& it = me();
        switch (action()) {
            case rises:
                if (it.sprite.y >= above_screen) {
                    it.place.y -= 0x800;
                    return;
                }
                look(sinks_in_front);
                return show_in(3, 26);
            case sinks_in_front:
                if (it.sprite.y > in_the_middle)
                    look(aims);
                else
                    it.place.y += 0x300;
                return;
            case aims:
                if (!it.flags.ended) return;
                look(waits);
                if (const ThingState* const missile = powers().send_huge_missile(); missile != nullptr)
                    keep(missile);
                else
                    it.owner = ThingName::nobody;
                return;
            case waits:
                if (++it.timer > longest && it.owner == ThingName::nobody) look(looks_up);
                return;
            case looks_up:
                if (it.flags.ended) look(rises_in_front);
                return;
            case rises_in_front:
                if (it.sprite.y >= above_screen) {
                    it.place.y -= 0x300;
                    return;
                }
                look(comes_down);
                return show_in(2, 9);
            case comes_down:
                it.place.y += 0x600;
                if (it.place.y < it.before.y) return;
                it.place.y = it.before.y;
                leave_level(false);
                return stand();
            default: return;
        }
    }

private:
    void leave_level(bool on) {
        PlayerState& it = me();
        it.flags.no_hits = it.flags.goes_through = it.flags.is_still = it.flags.belongs_to_scene = on;
        around().level().flags.stop_most = on;
        it.more().camera_waits = on;
    }
    void show_in(int priority, int order) {
        me().sprite.flags.priority = static_cast<std::uint8_t>(priority & 3);
        me().sprite.set_order(order);
    }
};

class ManyRockets final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr int longest = 48;
        PlayerMove::begin();
        PlayerState& it = me();
        if (it.charged_cells > 2) look(waits);
        if (it.charged_cells == 0 || it.charged_cells == 2)
            it.timer = 24;
        else if (it.charged_cells == 1)
            it.timer = 50;
        else
            it.steps_in_act = longest;
    }
    void step() override {
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        switch (action()) {
            case bends:
                if (!it.flags.ended) break;
                look(shoots);
                if (it.charged_cells != 2) it.flags.repeats = true;
                break;
            case shoots:
                --it.timer;
                if (is(32)) shoot_upwards();
                if (it.timer < 0) end(after_shots);
                break;
            case waits:
                if (it.flags.ended && it.owner == ThingName::nobody) look(sends);
                break;
            case sends:
                ++it.timer;
                if (it.timer == 1 || it.timer == 5 || it.timer == 9) send_one();
                if (it.flags.ended) it.flags.repeats = false;
                if (it.timer > it.steps_in_act) end(after_missiles);
                break;
            case after_shots:
            case after_missiles:
                if (!it.flags.ended) break;
                it.more().sends = false;
                return stand();
            default: break;
        }
        if (action() == after_shots || action() == after_missiles) {
            it.more().sends = false;
            if (goes_on_with({Next::strike, Next::jump})) return;
        }
        player_.slow_down();
    }

private:
    enum : std::int16_t { bends = 18, shoots = 19, after_shots = 20, waits = 21, sends = 22, after_missiles = 23 };
    void end(int then) {
        look(then);
        me().flags.repeats = false;
        me().more().sends = false;
    }
    void shoot_upwards() {
        constexpr int strike = 113, steep = 48;
        constexpr Body::Pair from{4, -24};
        const bool one_rocket = me().charged_cells == 2;
        const int speed = player_.random(256) | 0x600;
        const int angle = one_rocket ? steep : player_.random(64) + 15;
        const int across = engine::sine(angle + engine::full_turn / 4), down = engine::sine(angle);
        const Body::Pair goes{in_16_bits(speed * across >> 14), in_16_bits(speed * down >> 14)};
        if (one_rocket)
            powers().send_small_rocket(goes);
        else
            shoot(from, goes, {across >> 8, down >> 8}, strike);
    }
    void send_one() {
        constexpr int strike = 112;
        const int x = me().timer * 2 - 16;
        const int y = player_.random(8) | ~47;
        const int speed = player_.random(128) + 0x160;
        const int acceleration = player_.random(4) + 32;
        keep(send_missile({x, y}, speed, acceleration, 2, 60, 64, strike));
    }
};

constexpr MoveKind kinds[]{
    {"grabbing_arm", make_move<GrabbingArm>}, {"throws_stone", make_move<ThrowsStone>}, {"bends_to_jump", make_move<BendsToJump>},
    {"rocket_jump", make_move<RocketJump>}, {"falls_hard", make_move<FallsHard>}, {"lands_hard", make_move<LandsHard>}, {"large_rocket", make_move<LargeRocket>},
    {"skids_heavily", make_move<SkidsHeavily>}, {"huge_missile", make_move<HugeMissile>}, {"many_rockets", make_move<ManyRockets>},
};

}  // namespace

MakesMove pilafs_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
