#pragma once
// How fast the processor runs: at full speed while something is read or a step takes long, otherwise only as fast as the game needs it.
#include "Engine/Interfaces/Platform.hpp"

#include <cstdint>

namespace engine {

class Pace {
public:
    // In MHz; 0: what the machine thinks is enough.
    Pace(System& system, int megahertz);

    void loads();
    // How long the game had to work in this step, in microseconds. `writes`: something is being saved, now nobody should fall asleep
    void end_step(std::uint32_t worked, bool writes);

private:
    static constexpr int quiet_steps = 60;           // after the last reading or long step; menus read a little again and again
    static constexpr std::uint32_t long_step = 10'000;  // of the 16,683 that there are: faster before a picture is lost

    void change(int megahertz);

    System& system_;
    int usual_;
    int now_;
    int quiet_ = 0;
};

}  // namespace engine
