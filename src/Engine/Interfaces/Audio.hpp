#pragma once
// The loudspeaker.
#include "Engine/Audio/Mixing/Mixing.hpp"

#include <cstdint>
#include <span>

namespace engine {

class Sound {
public:
    virtual ~Sound() = default;
    // Called once before the first samples. A machine without a loudspeaker says so in its log, the game goes on.
    virtual void open() = 0;
    virtual int rate() const = 0;  // samples a second
    // Pairs of left and right. They are played after everything that waits already.
    virtual void add(std::span<const std::int16_t> samples) = 0;
    // Has it mixed by somebody beside the game, to be played after everything that waits already. False: this machine has nobody for it, the caller mixes and calls add().
    virtual bool mix(const sound::MixRequest& /*request*/) { return false; }
    // How many pairs still wait, those included that are not mixed yet.
    virtual int waiting() const = 0;
};

}  // namespace engine
