#include "Tools/Package/MenuMusic.hpp"

#include "Engine/Audio/SoundFeed.hpp"
#include "Engine/Audio/SoundMachine.hpp"
#include "Tools/Package/PackWriter.hpp"

#include <algorithm>
#include <cmath>

namespace tools {
namespace {

constexpr std::uint32_t rate = 44100;
constexpr std::uint32_t fade_seconds = 3;

std::vector<std::uint8_t> as_wav(const std::vector<std::int16_t>& samples) {
    PackWriter file;
    const auto name = [&file](const char* letters) { file.raw(reinterpret_cast<const std::uint8_t*>(letters), 4); };
    std::uint32_t format_size = 16, bytes_a_second = rate * 4;
    auto data_size = static_cast<std::uint32_t>(samples.size() * 2), size = data_size + 36;
    std::uint32_t rate_there = rate;
    std::uint16_t plain = 1, channels = 2, bytes_a_pair = 4, bits = 16;
    name("RIFF");
    file(size);
    name("WAVE");
    name("fmt ");
    file(format_size, plain, channels, rate_there, bytes_a_second, bytes_a_pair, bits);
    name("data");
    file(data_size);
    for (const std::int16_t sample : samples) {
        auto bytes = static_cast<std::uint16_t>(sample);
        file(bytes);
    }
    return std::move(file.bytes);
}

}  // namespace

std::vector<std::uint8_t> wav_of_song(const engine::Assets& assets, int song, int seconds) {
    engine::sound::SoundLibrary library = assets.sounds();
    engine::sound::SoundMachine machine;
    machine.open(library);
    engine::sound::SoundLibrary music = assets.sounds_of_music(assets.music().front(), library);
    machine.exchange(library, music);
    machine.start(song);

    const std::size_t all = static_cast<std::size_t>(seconds) * rate;
    std::vector<std::int16_t> samples;
    std::vector<int> sum;
    double due = 0;
    while (samples.size() < 2 * all) {
        due += rate / engine::steps_per_second;
        const auto pairs = std::min(static_cast<std::size_t>(due), all - samples.size() / 2);
        due -= static_cast<double>(pairs);
        machine.step();
        const std::size_t before = samples.size();
        sum.assign(2 * pairs, 0);
        samples.resize(before + 2 * pairs);
        engine::sound::mix(machine.take(pairs), sum, std::span(samples).subspan(before));
    }
    constexpr std::size_t fade = fade_seconds * rate;
    for (std::size_t left = 0; left < std::min(fade, all); ++left)
        for (std::size_t side = 1; side <= 2; ++side) {
            std::int16_t& sample = samples[samples.size() - 2 * left - side];
            sample = static_cast<std::int16_t>(std::lround(sample * static_cast<double>(left) / fade));
        }
    return as_wav(samples);
}

}  // namespace tools
