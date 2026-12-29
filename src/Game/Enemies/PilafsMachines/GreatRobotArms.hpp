#pragma once
// The pictures and the weapons of the largest machine.
#include "Game/Enemies/PilafsMachines/GreatRobot.hpp"

#include <array>

namespace game {

// All that is seen of it: five parts of its body and three weapons. They stay behind when it is broken.
class GreatRobotArms final : public Helper {
public:
    GreatRobotArms(Surroundings& around, GreatRobot& robot, ThingState& its_state) : Helper(around, &its_state), robot_(robot) {}
    bool enter() override;

    static constexpr int hatch = 2;  // the weapons before it are the arms
    static bool is_busy(const ThingState& arms, int weapon) { return (arms.more_flags & busy(weapon)) != 0; }

private:
    // What an arm does, in the order of its pictures
    enum Phase : int {
        rises, is_ready, sinks, opens_to_throw, throws, opens_for_rocket, sends_rocket, recoils, lifts_gun, aims, lowers_gun, fires, aims_low, fires_low, count_of_phases
    };
    enum HatchPhase : int { opens = 28, holds_rocket, closes, opens_wide, holds_missile, closes_again, opens_once_more, has_sent, is_closed };
    struct Weapon {
        ThingSprite sprite;
        bool ended = false;  // its picture
        int wait = 0;
        int times = 0;  // that the picture is shown
        int rest = 0;   // or how many are still to come
        int shots = 0;
    };

    static constexpr std::uint32_t busy(int weapon) { return 1u << (28 + weapon); }
    void put_away(int weapon) { me().more_flags &= ~busy(weapon); }
    bool begins(int weapon);
    bool shared_phase(int arm, Phase first_of_move);
    Phase phase(int arm) { return static_cast<Phase>(weapons_[static_cast<std::size_t>(arm)].sprite.variant % count_of_phases); }
    void go_to(int arm, Phase next);
    static Body::Pair muzzle(int arm, int below) { return {arm == 0 ? 34 : -8, below}; }

    void behave() override;
    void draw() override;
    void go_with_robot();
    void choose_colours();
    void use_arm(int arm);
    void throw_bombs(int arm);
    void send_rocket(int arm);
    void shoot(int arm);
    void send_bullet(int arm);
    void send_smoke(int arm);
    void send_rocket_from_hatch();
    void send_missiles_from_hatch();
    void begin_to_lie();

    GreatRobot& robot_;  // only as long as it has an owner
    std::array<ThingSprite, 5> body_;
    std::array<int, 5> colours_{};
    std::array<Weapon, 3> weapons_;
    int throw_speed_ = 0;
    bool is_broken_ = false;
};

}  // namespace game
