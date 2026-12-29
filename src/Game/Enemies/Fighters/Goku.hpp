#pragma once
// Fights the player when that one is somebody else: strikes, kicks from the air, whirls his pole and sends the Kamehameha.
#include "Game/Enemies/Fighters/TurtleStudent.hpp"

namespace game {

class Goku final : public TurtleStudent {
public:
    using TurtleStudent::TurtleStudent;
    bool enter() override;

private:
    enum Step : int {
        walks = 3, last_strike = 18, kicks_down = 27, draws_back = 36, flies_with_kick = 37, ends_kick = 38, takes_pole = 41, whirls_pole = 42, strikes_with_pole = 43
    };
    enum Jump : int { after_him, away, straight_up };

    const char* colours_of_fury() const override { return is_strong() ? "goku-2" : "goku-1"; }
    void guard() override;
    void choose() override;
    void choose_near();

    void wait_nearby() override;
    void begin_to_run();
    void run();
    void begin_to_hop(int step, int speed);
    void hop_off();
    void end_hop() override;
    void crouch(Jump which);
    void leave_ground() override;
    bool act_in_air() override;
    void begin_to_kick();
    void kick();
    void begin_far_kick();
    void kick_far();
    void begin_combination();
    void strike_on();
    void begin_with_pole();
    void whirl_pole();
    void begin_wave(WavePower power);
    void send_at_once(WavePower power);
    bool turns_while_he_gathers() const override { return true; }
};

// His pole is a picture for itself
class GokusPole final : public Helper {
public:
    GokusPole(Surroundings& around, ThingState& goku, bool of_strong_one) : Helper(around, &goku), of_strong_one_(of_strong_one) {}
    bool enter() override;

private:
    void behave() override;
    bool of_strong_one_;
};

}  // namespace game
