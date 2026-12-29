#include "Tools/Package/Formats/Wav.hpp"

#include "Engine/Assets/Formats/Bytes.hpp"

namespace tools {

using namespace engine;

sound::Recording read_wav(std::span<const std::uint8_t> bytes) {
    ByteReader file(bytes);
    const bool riff = file.letters(4) == "RIFF";
    file.take(4);
    if (!riff || file.letters(4) != "WAVE") throw std::runtime_error("not a WAV file");
    sound::Recording result;
    while (!file.at_end()) {
        const auto name = file.letters(4);
        const std::uint32_t size = file.low_first(4);
        const auto content = file.take(size);
        if (size % 2 != 0 && !file.at_end()) file.take(1);
        ByteReader part(content);
        if (name == "fmt ") {
            const bool plain = part.low_first(2) == 1;
            const bool one_channel = part.low_first(2) == 1;
            result.rate = part.low_first(4);
            part.take(6);
            if (!plain || !one_channel || part.low_first(2) != 8) throw std::runtime_error("WAV: needs one channel of eight bits");
        } else if (name == "smpl") {
            part.take(28);
            const bool loops = part.low_first(4) != 0;
            if (loops) {
                part.take(12);
                result.loop_start = part.low_first(4);
            }
        } else if (name == "data") {
            result.samples.reserve(size);
            for (const std::uint8_t sample : content) result.samples.push_back(static_cast<std::int8_t>(sample ^ 0x80));
        }
    }
    return result;
}

}  // namespace tools
