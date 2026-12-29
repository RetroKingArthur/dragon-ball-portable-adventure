#pragma once
#include "Game/Player/Player.hpp"

namespace game {

enum class PlacedKind : std::uint16_t;

// He has found something that makes him stronger for good. Everybody else waits until he has shown it.
class PlayerGains final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act) override {}
    void step(Act act) override;

    void find(PlacedKind what);

private:
    void find_health();
    void find_energy();
    void find_strength();

    void glow();
    void send_wave();
    void strike();
    void shine(int health);  // gets so much back
    void darken();
    void brighten();
    void go_on();  // and all others
};

}  // namespace game
