#pragma once
// The largest of Pilaf's machines. It hovers before its place; both arms and the hatch in the middle have weapons of their own.
#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

#include <array>

namespace game {

class GreatRobot final : public WarMachine {
public:
    using WarMachine::WarMachine;
    bool enter() override;

private:
    friend class GreatRobotArms;
    enum Step : int { fights = 0, breaks = 3, still_breaks = 4, bursts = 5, is_broken = 6 };
    enum class ArmMove : std::uint8_t { none, throws, sends_rocket, shoots };
    enum class HatchMove : std::uint8_t { none, sends_rocket, sends_missile };

    bool can_guard() const override { return false; }
    void recover() override { begin_to_wait(); }
    void begin_to_wait();
    void wait();
    void forget_ended_moves();
    void choose_moves();
    ArmMove choose_arm_move();
    void hover();
    void stir_ground_below(bool goes_ahead);
    void choose_way();
    void begin_breaking();
    void break_apart();
    void burst_in_light();
    void lie_there();

    std::array<ArmMove, 2> arm_moves_{};
    HatchMove hatch_move_ = HatchMove::none;
    bool aims_low_ = false;
};

}  // namespace game
