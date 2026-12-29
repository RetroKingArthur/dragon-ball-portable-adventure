#pragma once
// A match of two machines: both make the same steps with the same buttons of both players, and calculate everything themselves. A step for which the
// other's buttons are missing is not made.
#include "Engine/Core/Maths/Checksum.hpp"
#include "Engine/Core/Maths/Random.hpp"
#include "Game/Input.hpp"
#include "Game/Network/NetworkPlay.hpp"

namespace game {

class SharedSteps {
public:
    SharedSteps(NetworkPlay* const& network, engine::Random& random) : network_(network), random_(random) {}

    // The match that the network has. From the next step on
    void begin();
    // Both machines do this in the same step
    void end();
    // The game begins anew
    void forget();

    bool is_on() const { return is_on_; }
    bool is_connected() const { return network_->state() == NetworkPlay::State::together; }
    // The next step, with the buttons that are held here now. False: nothing may move in this one
    bool step(engine::Buttons::Bits held);
    // So long that the player should be told
    bool waits_long() const { return is_on_ && waited_ > longest_unnoticed; }

    const engine::Buttons& buttons(std::size_t side) const { return buttons_[side]; }
    Input input(std::size_t side) const;
    int own_side() const { return match_.own_side; }
    const std::array<UnlockedInFights, 2>& unlocked() const { return match_.unlocked; }

    // Whether this is a step whose result is compared
    bool is_checked() const { return is_on_ && steps_ != 0 && steps_ % steps_between_checks == 0; }
    void check(const engine::Checksum& state) { network_->check(steps_, state.sum()); }

private:
    static constexpr std::uint32_t steps_between_checks = 20;
    static constexpr int longest_unnoticed = 40;

    NetworkPlay* const& network_;
    engine::Random& random_;
    bool is_on_ = false;
    NetworkPlay::Match match_;
    std::array<engine::Buttons, 2> buttons_;
    std::uint32_t steps_ = 0;
    int waited_ = 0;
};

}  // namespace game
