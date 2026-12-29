#pragma once
// The buttons of both players, step by step. A button that is pressed now counts a few steps later on both machines, so that it has time for its way; without
// those of the other one no step is made.
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace engine::network {

class Turns {
public:
    using Buttons = std::uint16_t;
    struct Both {
        Buttons own = 0;
        Buttons other = 0;
    };
    static constexpr int most_delay = 12;
    static constexpr std::uint32_t most_on_the_way = 48;  // of the own ones, until the other one says that he has them

    // The delay is a matter of each machine: the other one only gets the buttons with the numbers of their steps
    explicit Turns(int delay);
    int delay() const { return delay_; }
    void lengthen_delay();
    void shorten_delay();

    // What is pressed counts, however short it was and even if no step can be made now
    void notice(Buttons held) { pressed_ |= held; }
    // The next step. Nothing when the other's buttons for it are not here yet
    std::optional<Both> take(Buttons held);
    // So many steps could be made without another packet
    int store() const { return static_cast<int>(received_ - step_); }

    // What the other one needs again and again until he has it
    std::uint32_t first_on_the_way() const { return arrived_; }
    std::uint32_t count_on_the_way() const { return made_ - arrived_; }
    Buttons made(std::uint32_t step) const { return own_[step % room]; }
    void has_arrived(std::uint32_t next_wanted);

    std::uint32_t next_wanted() const { return received_; }
    void receive(std::uint32_t first, std::span<const Buttons> buttons);

private:
    static constexpr std::uint32_t room = 64;

    void make(Buttons buttons) { own_[made_++ % room] = buttons; }

    std::array<Buttons, room> own_{};
    std::array<Buttons, room> other_{};
    int delay_;
    Buttons pressed_ = 0;         // since the last step
    std::uint32_t step_ = 0;      // the next one
    std::uint32_t made_ = 0;      // the own ones end before this step
    std::uint32_t arrived_ = 0;   // those that the other one has
    std::uint32_t received_ = 0;  // the other's
};

}  // namespace engine::network
