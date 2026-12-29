// Moves of General Blue with his strange powers.
#include "Game/Player/Moves/Kinds.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/Demons/BigDemon.hpp"
#include "Game/Enemies/RedRibbon/BluePowers.hpp"
#include "Game/Things/Hits.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {

// General Blue
class ShootsAround final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        enum : std::int16_t { aims = 20, shoots = 21, lowers = 22 };
        constexpr int longest = 16, sound = 608;
        PlayerState& it = me();
        player_.slow_down();
        if (it.flags.ended) {
            if (action() == lowers) return stand();
            if (action() == aims) {
                for (int i = 0; i < 6; ++i) shoot_one();
                player_.play(sound);
                look(shoots);
            } else if (++it.count > longest) {
                look(lowers);
            }
        }
        player_.charge();
        if (it.flags.has_struck) goes_on_with({Next::strike, Next::jump, Next::wave});
    }

private:
    void shoot_one() {
        constexpr int strike = 129;
        const int speed = player_.random(256) + 0x400;
        const int angle = player_.random(64) - 31;
        const int faster = player_.random(16) + 24;
        const int across = engine::sine(angle + engine::full_turn / 4), down = engine::sine(angle);
        shoot({12, -8}, {speed * across >> 14, speed * down >> 14}, {faster * across >> 14, faster * down >> 14}, strike);
    }
};

class Rushes final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override {
        PlayerState& it = me();
        if (it.age <= 0x60)
            it.speed.x = in_16_bits(it.ahead(0x240));
        else
            player_.slow_down();
        if (it.age > 0x13f) it.sprite.speed = 16;
        if (it.count != 0 && it.contact.ground) {
            player_.dust_at_feet();
            it.speed.y = 0;
            player_.land_heavily();
            return stand();
        }
        if (it.flags.ended) return stand();
        if (it.flags.has_struck) it.timer = 1;
        player_.charge();
        if (it.timer != 0 && (goes_on_with({Next::jump, Next::wave}) || player_.dashes_again())) return;
        player_.remember_direction();
    }
};

// After a dive that has struck
class JumpsFromDive final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        me().flags.is_still = false;
        PlayerMove::begin();
    }
    void step() override {
        enum : std::int16_t { rises = 8, turns = 9 };
        constexpr int slow = -0x120;
        PlayerState& it = me();
        if (player_.strikes()) return;
        player_.charge();
        if (player_.lets_wave_go()) return;
        player_.hum();
        player_.open_menu();
        player_.move_in_air();
        if (action() == turns) {
            if (it.flags.ended) return player_.start(Act::fall);
        } else {
            if (it.contact.ceiling) it.speed.y = slow;
            if (it.speed.y >= slow) {
                look(turns);
                it.flags.repeats = it.flags.ended = false;
            }
        }
        if (it.speed.y < 0 || !it.contact.ground) return;
        player_.touch_down();
        player_.land_heavily();
        stand();
    }
};

// He looks at somebody who cannot move then, or lets stones fly: more with a longer charge
class StrangePowers final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        switch (it.charged_cells) {
            case 0: around().make(std::make_unique<StrangeLight>(around(), &it)); return;
            case 1:
                for (const int number : {0, 1, 2, 3}) keep(send_stone(number, 0));
                break;
            case 3: {
                const ThingState* const stone = send_stone(0, 4);
                it.owner = stone == nullptr ? ThingName::nobody : around().name_of(*stone);
                break;
            }
            case 2: break;
            default: return;
        }
        look(holds_hand_up);
    }
    void step() override {
        constexpr int longest = 40;
        PlayerState& it = me();
        switch (action()) {
            case looks_at_somebody:
                if (it.charged_cells == 0 && is(0xc0)) around().make(std::make_unique<FreezingWave>(around(), &it));
                if (!it.flags.ended) return;
                look(it.charged_cells == 0 ? lowers_head : holds_hand_up);
                it.sprite.speed = 24;
                return;
            case lowers_head:
            case lowers_hand:
                if (it.age <= 32) {
                    // The end of it is enough
                    it.age = in_16_bits(action() == lowers_head ? 0x300 : 0x180);
                    player_.begin_animation_at(it.age >> 4);
                }
                if (!it.flags.ended) return;
                it.more().sends = false;
                return stand();
            case holds_hand_up:
                if (it.charged_cells == 2) send_now_and_then();
                if (!it.flags.ended) return;
                look(sends);
                it.flags.repeats = true;
                return;
            case sends:
                if (it.charged_cells == 2) {
                    send_now_and_then();
                    if (it.timer <= longest) return;
                } else if (it.owner != ThingName::nobody) {
                    return;
                }
                look(lowers_hand);
                it.flags.repeats = false;
                return;
            default: return;
        }
    }

private:
    enum : std::int16_t { looks_at_somebody = 46, lowers_head = 47, holds_hand_up = 49, sends = 50, lowers_hand = 51 };
    ThingState* send_stone(int number, int kind) { return around().make(std::make_unique<StrangeStone>(around(), me(), number, static_cast<StrangeStone::Kind>(kind))); }
    // At the height of the nearest enemy
    void send_now_and_then() {
        constexpr int flies_across = 3;
        PlayerState& it = me();
        if ((++it.timer & 7) != 0) return;
        const ThingState* const enemy = around().find(around().nearest_enemy());
        send_stone(enemy == nullptr ? 0 : in_16_bits((it.place.y - enemy->place.y) >> 8), flies_across);
    }
};

constexpr MoveKind kinds[]{
    {"shoots_around", make_move<ShootsAround>}, {"rushes", make_move<Rushes>}, {"jumps_from_dive", make_move<JumpsFromDive>},
    {"strange_powers", make_move<StrangePowers>},
};

}  // namespace

MakesMove blues_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
