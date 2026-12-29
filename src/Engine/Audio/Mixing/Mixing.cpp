#include "Engine/Audio/Mixing/Mixing.hpp"

#include <algorithm>

namespace engine::sound {
namespace {

constexpr int ramp = 48;  // samples in which a new loudness is reached

class RampRun {
public:
    explicit RampRun(const Ramp& how) : value_(how.from), goal_(how.to), change_((how.to - how.from) / ramp) {}
    [[gnu::always_inline]] int next() {
        if (left_ > 0) value_ = --left_ == 0 ? goal_ : value_ + change_;
        return value_;
    }

private:
    int value_;
    int goal_;
    int change_;
    int left_ = ramp;
};

// `value`: a sample of 16 bits
[[gnu::always_inline]] inline int at_volume(int value, int volume) {
    constexpr int kept = 14;  // of the volume, so that the product has room in 32 bits
    return value * (volume >> (volume_bits - kept)) >> (15 + kept - full_scale_bits);
}

// Takes the corner off a jump of a wave, so that no false tones are heard. `place` and `width` are in parts of the wave.
float round_corner(float place, float width) {
    if (place < width) {
        const float t = place / width;
        return t + t - t * t - 1;
    }
    if (place > 1 - width) {
        const float t = (place - 1) / width;
        return t * t + t + t + 1;
    }
    return 0;
}

[[gnu::always_inline]] inline float next_place(float place, float pace) {
    place += pace;
    return place >= 1 ? place - 1 : place;
}

void add_square(std::span<int> sum, const SquarePart& square) {
    constexpr float loudest = 32767;
    RampRun right(square.right);
    RampRun left(square.left);
    float place = square.place;
    for (std::size_t i = 0; i + 1 < sum.size(); i += 2) {
        float down = place - square.high;
        if (down < 0) down += 1;
        const float wave = (place < square.high ? 1.0F : -1.0F) + round_corner(place, square.pace) - round_corner(down, square.pace);
        const int value = static_cast<int>(wave * loudest);
        sum[i] += at_volume(value, left.next());
        sum[i + 1] += at_volume(value, right.next());
        place = next_place(place, square.pace);
    }
}

void add_recording(std::span<int> sum, const RecordingPart& recording) {
    const std::uint32_t size = recording.size;
    const std::uint32_t loop_start = recording.loop_start;
    const bool loops = loop_start < size;
    const auto pace_whole = static_cast<std::uint32_t>(recording.pace >> 32);
    const auto pace_part = static_cast<std::uint32_t>(recording.pace);
    const std::int8_t* const recorded = recording.samples;
    RampRun right(recording.right);
    RampRun left(recording.left);
    auto place = static_cast<std::uint32_t>(recording.place >> 32);
    auto part = static_cast<std::uint32_t>(recording.place);
    for (std::size_t i = 0; i + 1 < sum.size(); i += 2) {
        if (place >= size) {
            if (!loops) break;
            place = loop_start + (place - loop_start) % (size - loop_start);
        }
        const int first = recorded[place];
        const int second = recorded[place + 1 < size ? place + 1 : loops ? loop_start : size - 1];
        const int value = first * 256 + ((second - first) * static_cast<int>(part >> 16) >> 8);
        sum[i] += at_volume(value, left.next());
        sum[i + 1] += at_volume(value, right.next());
        part += pace_part;
        place += pace_whole + (part < pace_part ? 1 : 0);
    }
}

}  // namespace

int Ramp::after(std::size_t samples) const { return samples >= ramp ? to : from + (to - from) / ramp * static_cast<int>(samples); }

float place_after(const SquarePart& square, std::size_t samples) {
    float place = square.place;
    for (std::size_t i = 0; i < samples; ++i) place = next_place(place, square.pace);
    return place;
}

void add_to(std::span<int> sum, const MixRequest& request) {
    sum = sum.first(2 * request.pairs);
    for (std::size_t i = 0; i < request.square_count; ++i) add_square(sum, request.squares[i]);
    for (std::size_t i = 0; i < request.recording_count; ++i) add_recording(sum, request.recordings[i]);
}

void mix(const MixRequest& request, std::span<int> sum, std::span<std::int16_t> samples) {
    const std::size_t count = 2 * request.pairs;
    for (std::size_t i = 0; i < count; ++i) sum[i] = 0;
    add_to(sum, request);
    for (std::size_t i = 0; i < count; ++i) samples[i] = static_cast<std::int16_t>(std::clamp(sum[i] >> (full_scale_bits - 15), -32768, 32767));
}

}  // namespace engine::sound
