#pragma once
// Keeps the game at its speed.
#include <cstdint>

namespace engine {

class Clock {
public:
    virtual ~Clock() = default;
    // Waits until the next step is due. A long break (the lid was closed) is not caught up. A machine whose screen is nearly as fast as the steps may
    // go with the screen.
    virtual void wait_for_step(double steps_per_second) = 0;
    // The game is behind its time: a picture may be left out. Never on a machine that is fast enough.
    virtual bool is_late() const { return false; }
    // Since some moment in the past
    virtual std::uint64_t microseconds() const = 0;
};

}  // namespace engine
