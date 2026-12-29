#pragma once
// The last part of the sound: many voices become samples. What is to be heard in a step is written into a request first, with everything that belongs to it. So another
// processor can do the work: it needs no more than the request and the recordings, and keeps nothing from one request to the next.
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace engine::sound {

// The sound of all voices together is added up in whole numbers with room above and below: this one is the loudest a loudspeaker can play
inline constexpr int full_scale_bits = 19;
inline constexpr int full_scale = 1 << full_scale_bits;

inline constexpr std::size_t most_recordings = 12;  // that sound together
inline constexpr std::size_t most_squares = 2;

inline constexpr int volume_bits = 22;  // of the factor for full loudness

// Such a factor is reached after a few samples, against clicks
struct Ramp {
    int from = 0;
    int to = 0;
    int after(std::size_t samples) const;
};

struct RecordingPart {
    const std::int8_t* samples = nullptr;
    std::uint32_t size = 0;
    std::uint32_t loop_start = 0;  // the size: it ends there
    std::uint64_t place = 0;       // in 1 / 2^32
    std::uint64_t pace = 0;        // from one sample to the next
    Ramp left;
    Ramp right;
};

struct SquarePart {
    float place = 0;  // in the wave, 0 to 1
    float pace = 0;
    float high = 0;  // this part of the wave is up
    Ramp left;
    Ramp right;
};

struct MixRequest {
    std::uint32_t pairs = 0;  // of left and right
    std::uint32_t recording_count = 0;
    std::uint32_t square_count = 0;
    std::array<SquarePart, most_squares> squares;
    std::array<RecordingPart, most_recordings> recordings;
};

// Both ask nothing of the system and take no memory. `sum`: pairs of left and right, at least as many as the request has.
void add_to(std::span<int> sum, const MixRequest& request);
void mix(const MixRequest& request, std::span<int> sum, std::span<std::int16_t> samples);

// Where the wave is after so many samples; in the same small steps as the mixing takes, so that the next request goes on exactly there
float place_after(const SquarePart& square, std::size_t samples);

}  // namespace engine::sound
