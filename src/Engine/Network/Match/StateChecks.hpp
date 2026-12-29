#pragma once
// Finds out when two machines have not calculated the same: now and then both send a number for the whole state of their game.
#include <array>
#include <cstdint>

namespace engine::network {

struct StateCheck {
    std::uint32_t step = 0;  // 0: none yet
    std::uint32_t sum = 0;
};

class StateChecks {
public:
    static constexpr std::uint32_t distance = 20;  // of steps with a check

    void add_own(StateCheck check);
    void add_other(StateCheck check);
    StateCheck last_own() const { return last_own_; }
    bool differ() const { return differ_; }

private:
    using Last = std::array<StateCheck, 8>;
    static void add(StateCheck check, Last& to);
    void compare(std::uint32_t step);

    Last own_{};
    Last other_{};
    StateCheck last_own_;
    bool differ_ = false;
};

}  // namespace engine::network
