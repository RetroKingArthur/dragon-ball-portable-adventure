#pragma once
// Hands the sound of each step to the loudspeaker.
#include "Engine/Interfaces/Audio.hpp"
#include "Engine/Audio/SoundMachine.hpp"

#include <vector>

namespace engine {

inline constexpr double steps_per_second = 16777216.0 / 280896.0;  // of the original: 59.73

class SoundFeed {
public:
    explicit SoundFeed(Sound& sound) : sound_(sound) {}
    void take_step(sound::SoundMachine& music);

private:
    Sound& sound_;
    double due_ = 0;
    std::vector<int> sum_;                // of all voices
    std::vector<std::int16_t> samples_;
};

}  // namespace engine
