#include "Engine/Audio/SoundFeed.hpp"

#include <algorithm>

namespace engine {

void SoundFeed::take_step(sound::SoundMachine& music) {
    // The clocks of the loudspeaker and of the steps never agree completely: a few samples more or less keep the reserve at its size
    const int reserve = sound_.rate() / 20;  // a twentieth of a second
    const int most = 4 * reserve;
    const int waiting = sound_.waiting();
    if (waiting > most) {
        sound_.mix(music.take(0));  // nothing to hear, but who mixes may stand still, and only finds out when asked
        return;
    }
    if (waiting == 0) sound_.add(std::vector<std::int16_t>(2 * static_cast<std::size_t>(reserve)));
    due_ += sound_.rate() / steps_per_second * (1 + 0.005 * std::clamp((reserve - waiting) / static_cast<double>(reserve), -1.0, 1.0));
    const auto count = static_cast<std::size_t>(due_);
    due_ -= static_cast<double>(count);
    const sound::MixRequest request = music.take(count);
    if (sound_.mix(request)) return;
    sum_.resize(2 * count);
    samples_.resize(2 * count);
    sound::mix(request, sum_, samples_);
    sound_.add(samples_);
}

}  // namespace engine
