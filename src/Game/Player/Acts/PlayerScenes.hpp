#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// When the buttons do not move him: he appears in a level, waits while others talk, and leaves it
class PlayerScenes final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act act) override;
    void step(Act act) override;

    // He stands there and the picture goes; the next level begins at `entrance`. False if he is busy, `at_once`: that does not matter
    bool leave(int entrance, bool at_once);
    // If this was the last level: says so
    void cheer_if_done();
    void call_cloud();
    void leave_cloud();

private:
    void begin_entering();
    void begin_watching();
    void enter();
    void watch();
    void wait_for_end();

    void go_on_in_scene();
    void go();
    void begin_what_follows();
    void show_end_of_mode();
    bool begin_next_scene();
    bool turns_into_robot();  // the battle jacket: as he does so, he keeps his look
};

}  // namespace game
