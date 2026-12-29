#include "Backends/Renderer/PSPGU/MixedPalettes.hpp"

#include <pspgu.h>

#include <algorithm>
#include <cstddef>

namespace platforms::psp {
namespace {

constexpr int strengths = 32;

// For 0 to 16 sixteenths. Tried out: with them the fewest colours are wrong, none for an even number of sixteenths but 6, 10 and 14. A wrong one is one step of 31 away.
constexpr std::array<std::uint8_t, 17> factors{0, 15, 31, 46, 61, 77, 93, 108, 121, 139, 155, 170, 185, 201, 217, 232, 241};

// What the chip makes of a colour that is in the picture
int behind(int strength, int factor) {
    const int wide = strength << 3 | strength >> 2;
    return (2 * wide + 1) * (2 * factor + 1) >> 10;
}

}  // namespace

unsigned MixedPalettes::factor_behind(int sixteenths) { return factors[static_cast<std::size_t>(sixteenths)]; }

// The chip adds both and drops the last three bits. For each strength in front: from which value on, and up to which one, does that give the right result with everything behind it?
void MixedPalettes::prepare(int part_in_front, int part_behind) {
    if (part_in_front == part_in_front_ && part_behind == part_behind_) return;
    part_in_front_ = part_in_front;
    part_behind_ = part_behind;
    std::array<int, strengths> chip{};
    for (int i = 0; i < strengths; ++i) chip[static_cast<std::size_t>(i)] = behind(i, factors[static_cast<std::size_t>(part_behind)]);
    for (int front = 0; front < strengths; ++front) {
        int least = 0;
        int most = 255;
        for (int i = 0; i < strengths; ++i) {
            const int right = std::min(strengths - 1, (front * part_in_front + i * part_behind) >> 4);
            const int rest = 8 * right - chip[static_cast<std::size_t>(i)];
            least = std::max(least, rest);
            if (right < strengths - 1) most = std::min(most, rest + 7);
        }
        front_[static_cast<std::size_t>(front)] = static_cast<std::uint8_t>(std::clamp((least + most) / 2, 0, 255));
    }
}

const std::uint32_t* MixedPalettes::palette(const renderers::Colour* from, int part_in_front, int part_behind) {
    for (const Made& made : made_)
        if (made.from == from && made.part_in_front == part_in_front && made.part_behind == part_behind) return made.colours;
    prepare(part_in_front, part_behind);
    constexpr std::size_t count = 256;
    constexpr std::uintptr_t line = 64;  // the chip takes palettes only from such places
    const auto room = reinterpret_cast<std::uintptr_t>(sceGuGetMemory(count * sizeof(std::uint32_t) + line));
    auto* const colours = reinterpret_cast<std::uint32_t*>((room + line - 1) / line * line);
    for (std::size_t i = 0; i < count; ++i) {
        const unsigned colour = from[i];
        const auto part = [&](int shift) { return static_cast<std::uint32_t>(front_[colour >> shift & 31]); };
        colours[i] = (colour >> 15 != 0 ? 0xff000000u : 0u) | part(10) << 16 | part(5) << 8 | part(0);
    }
    made_.push_back({from, part_in_front, part_behind, colours});
    return colours;
}

}  // namespace platforms::psp
