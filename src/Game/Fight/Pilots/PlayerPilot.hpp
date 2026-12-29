#pragma once
// Turns the buttons of a player into orders for his fighter: also two presses after each other, and two buttons nearly at the same time.
#include "Game/Fight/Fighters/Fighter.hpp"
#include "Game/Screens/Screen.hpp"

#include <array>

namespace game {

class SharedSteps;

class PlayerPilot final : public Screen {
public:
    // `shared`: he sits at another machine, and his buttons come from there
    PlayerPilot(TwoFighters& two, int side, const SharedSteps* shared = nullptr) : two_(two), side_(side), shared_(shared) {}
    void start() { begins_ = true; }
    bool step(const Input& input) override;

private:
    enum class Way : std::uint8_t { none, forward, back, up, down };
    // Something that counts for a few steps after it was pressed
    class Echo {
    public:
        void start(int steps) { left_ = steps; }
        void end() { left_ = 0; }
        void step() { left_ -= left_ > 0 ? 1 : 0; }
        bool lasts() const { return left_ > 0; }

    private:
        int left_ = 0;
    };

    void read_shoulders(const Input& input);
    void read_directions(const Input& input, Action forward, Action back);
    void read_strike(const Input& input, Action forward, Action back);
    // True the second time
    static bool pressed_twice(Echo& first, int steps);
    void remember(Way way);

    TwoFighters& two_;
    int side_ = 0;
    const SharedSteps* shared_;
    bool begins_ = false;
    std::uint32_t orders_ = 0;
    bool charged_ = false;
    Echo first_forward_;
    Echo first_back_;
    Echo after_up_;
    Echo last_way_left_;
    Way last_way_ = Way::none;
    Echo charge_pressed_;
    Echo guard_pressed_;
};

}  // namespace game
