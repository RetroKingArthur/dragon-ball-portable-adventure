// Moves of the robots and of the drone.
#include "Game/Player/Moves/Kinds.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/Pictures/ThingSprite.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

// The pirate robot
class Skids final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { leans = 15, slides = 16, gets_up = 17 };
        constexpr int longest = 16, fast = 0x80;
        PlayerState& it = me();
        if (lands(Lands::like_heavy_ones)) return stand();
        if (it.flags.ended) {
            if (action() == gets_up) return stand();
            if (action() == leans) {
                it.sprite.speed = 16;
                look(slides);
            } else if (++it.timer > longest) {
                look(gets_up);
            }
        }
        player_.charge();
        if (it.flags.has_struck && goes_on_with({Next::strike, Next::jump, Next::wave})) return;
        player_.drift();
        slides_fast(fast);
    }
};

class Rolls final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { bends = 24, rolls = 25, gets_up = 26 };
        constexpr int longest = 24;
        PlayerState& it = me();
        player_.slow_down_fast();
        lands(Lands::like_heavy_ones);
        player_.charge();
        if (it.flags.has_struck && goes_on_with({Next::strike, Next::jump, Next::wave})) return;
        switch (action()) {
            case bends:
                if (!it.flags.ended) return;
                look(rolls);
                it.flags.repeats = true;
                return;
            case rolls:
                if ((++it.timer & 3) == 0) it.flags.has_struck = false;
                if (it.timer <= longest) return;
                look(gets_up);
                it.flags.repeats = false;
                return;
            case gets_up:
                if (it.flags.ended) stand();
                return;
            default: return;
        }
    }
};

// Bullets for a short charge, flames for a long one
class SpitsFire : public PlayerMove {
public:
    using PlayerMove::PlayerMove;

protected:
    Body::Pair from(const char* name) const { return {element_in_plan(name, 0), element_in_plan(name, 1)}; }
    void spit_bullets(int then) {
        constexpr int strike = 90;
        PlayerState& it = me();
        --it.timer;
        if (is(16)) spray(from("from_"), strike);
        if (it.timer < 0) end(then);
    }
    void spit_flames(int then) {
        constexpr int last_ones_fly = 8;
        PlayerState& it = me();
        if (it.timer <= last_ones_fly) {
            it.flags.repeats = false;
        } else if ((it.timer & 3) == 0) {
            // To the middle, and in turn above and below
            it.steps_in_act = static_cast<std::int8_t>((it.steps_in_act + 1) & 3);
            powers().send_flame(from("flame_from"), (it.steps_in_act & 1) != 0 ? it.steps_in_act >> 1 : 2);
        }
        if (it.timer < 0) end(then);
    }
    void end(int then) {
        look(then);
        me().flags.repeats = false;
    }
};

class SpitsFireSliding final : public SpitsFire {
public:
    using SpitsFire::SpitsFire;
    void begin() override {
        constexpr std::array<std::int16_t, 4> steps{28, 28, 40, 64};
        PlayerMove::begin();
        PlayerState& it = me();
        it.flags.repeats = true;
        if (it.charged_cells > 1) look(spits_flames);
        it.timer = steps.at(static_cast<std::size_t>(it.charged_cells >= 0 && it.charged_cells < 3 ? it.charged_cells : 3));
    }
    void step() override {
        constexpr int fast = 0x80;
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        switch (action()) {
            case spits_bullets: spit_bullets(after_bullets); break;
            case spits_flames:
                --it.timer;
                spit_flames(after_flames);
                break;
            case after_bullets:
            case after_flames:
                if (it.flags.ended) return stand();
                break;
            default: break;
        }
        if ((action() == after_bullets || action() == after_flames) && goes_on_with({Next::strike, Next::jump})) return;
        if (it.charged_cells == 1)
            player_.drift();
        else
            player_.slow_down_fast();
        slides_fast(fast);
    }

private:
    enum : std::int16_t { spits_bullets = 19, after_bullets = 20, spits_flames = 22, after_flames = 23 };
};

class SpitsFireAround final : public SpitsFire {
public:
    using SpitsFire::SpitsFire;
    void begin() override {
        constexpr std::array<std::int16_t, 4> steps{32, 48, 64, 80};
        PlayerMove::begin();
        PlayerState& it = me();
        it.timer = steps.at(static_cast<std::size_t>(it.charged_cells >= 0 && it.charged_cells < 3 ? it.charged_cells : 3));
    }
    void step() override {
        enum : std::int16_t { bends = 45, spits = 46, gets_up = 47 };
        PlayerState& it = me();
        lands(Lands::like_heavy_ones);
        switch (action()) {
            case bends:
                if (!it.flags.ended) break;
                look(spits);
                it.flags.repeats = true;
                it.sprite.speed = 16;
                break;
            case spits:
                --it.timer;
                player_.turn_by_buttons();
                spit_flames(gets_up);
                break;
            case gets_up:
                if (it.flags.ended) return stand();
                break;
            default: break;
        }
        if (action() == gets_up && goes_on_with({Next::strike, Next::jump})) return;
        player_.slow_down_fast();
    }
};

// The robot
class ShootsWalking final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { raises = 18, shoots = 19, lowers = 20 };
        constexpr int strike = 34;
        PlayerState& it = me();
        if (player_.jumps()) return;
        player_.run();
        lands();
        if (action() == shoots && is(32)) {
            shoot({16, -8}, {0x400, 0}, {32, 0}, strike);
            it.charged_cells = 1;
        }
        if (it.flags.ended) {
            if (action() == lowers) {
                it.blows_in_air = 0;
                return stand();
            }
            look(action() + 1);
        }
        player_.charge();
        if (it.charged_cells != 0) goes_on_with({Next::strike, Next::wave});
    }
};

class FindingMissile final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        // One after the other
        if (me().owner == ThingName::nobody || player_.doing() == Player::Doing{Act::own, number()}) PlayerMove::begin();
    }
    void step() override {
        enum : std::int16_t { shoots = 46, waits = 47 };
        constexpr int strike = 137;
        PlayerState& it = me();
        player_.slow_down();
        lands();
        if (action() == shoots) {
            if (is(64)) {
                keep(send_missile({30, -8}, 0x500, 24, 2, 60, 64, strike));
                it.timer = 1;
            }
            if (is(160)) it.timer = 1;
            if (it.flags.ended) look(waits);
        } else if (action() == waits && it.owner == ThingName::nobody && it.flags.ended) {
            return stand();
        }
        if (it.timer != 0) player_.strikes();
    }
};

class LargeShot final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        if (me().owner != ThingName::nobody) return;
        PlayerMove::begin();
        PlayerState& it = me();
        if (it.charged_cells >= 0 && it.charged_cells <= 3) it.steps_in_act = static_cast<std::int8_t>(it.charged_cells * 2);
        keep(powers().send_large_shot(it.charged_cells));
    }
    void step() override {
        if (player_.jumps()) return;
        player_.run();
        lands();
        if (action() == plan().look && me().flags.ended) return stand();
        player_.strikes();
    }
};

// The drone
class ShootsFlying final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        constexpr int strike = 129, longest = 18, longest_after_others = 40;
        PlayerState& it = me();
        if (action() == plan().look) {
            player_.slow_down_flying();
            if (is(32)) shoot({4, 8}, {0x500, 0}, {0, 0}, strike);
            if (++it.timer > (it.blows_in_air != 0 ? longest_after_others : longest)) return stand();
        }
        if (it.age > 0x7f) player_.strikes();
    }
};

class ShootsDown final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        constexpr int strike = 129, longest = 46;
        PlayerState& it = me();
        if (action() == plan().look) {
            player_.slow_down_flying();
            if (is(32)) shoot({4, 8}, {0x389, 0x389}, {0, 0}, strike);
            if (++it.timer > longest) return stand();
        }
        if (it.age > 0x7f) player_.strikes();
    }
};

class ShootsOn final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        constexpr std::array<std::int16_t, 4> shots{4, 7, 9, 14};
        PlayerMove::begin();
        PlayerState& it = me();
        if (it.charged_cells >= 0 && it.charged_cells <= 3) it.count = shots.at(static_cast<std::size_t>(it.charged_cells));
    }
    void step() override {
        constexpr int strike = 127, longest = 20;
        PlayerState& it = me();
        if (action() != plan().look) return;
        player_.slow_down_flying();
        if (is(32)) shoot({4, 8}, {0x700, 0}, {0, 0}, strike);
        if (is(64) && it.count != 0) {
            --it.count;
            it.sprite.begin_again();
            it.timer = 0;
        }
        if (++it.timer > longest) stand();
    }
};

constexpr MoveKind kinds[]{
    {"skids", make_move<Skids>}, {"rolls", make_move<Rolls>}, {"spits_fire", make_move<SpitsFireSliding>}, {"spits_fire_around", make_move<SpitsFireAround>},
    {"shoots_walking", make_move<ShootsWalking>}, {"finding_missile", make_move<FindingMissile>}, {"large_shot", make_move<LargeShot>},
    {"shoots_flying", make_move<ShootsFlying>}, {"shoots_down", make_move<ShootsDown>}, {"shoots_on", make_move<ShootsOn>},
};

}  // namespace

MakesMove machines_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
