#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// What Goku can do besides his blows, and some others with him: he grabs somebody, whirls his pole, throws himself at others, and sends a wave
class PlayerAttacks final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act act) override;
    void step(Act act) override;

private:
    void begin_grab();
    void begin_swing();
    void begin_whirl();
    void begin_throw();
    void begin_wave();

    void grab();
    void swing();
    void whirl();
    void throw_himself();
    void send();

    void stop_charging();
    void hit_the_mark();  // he has struck somebody with himself
};

}  // namespace game
