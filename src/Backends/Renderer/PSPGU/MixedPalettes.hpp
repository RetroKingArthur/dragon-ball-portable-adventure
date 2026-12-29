#pragma once
// Palettes for a layer that is mixed with what lies behind it. The original mixes in sixteenths and rounds once at the end. The chip takes a part of each side in its own
// way of rounding; so the side in front gets its part here, in a finer palette, with just what makes the end result right.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace platforms::psp {

class MixedPalettes {
public:
    static unsigned factor_behind(int sixteenths);  // for the chip

    // Forgets all of the last picture; they lie in its list of commands
    void begin() { made_.clear(); }
    // 256 colours with eight bits for each part
    const std::uint32_t* palette(const renderers::Colour* from, int part_in_front, int part_behind);

private:
    struct Made {
        const renderers::Colour* from;
        int part_in_front, part_behind;
        const std::uint32_t* colours;
    };
    void prepare(int part_in_front, int part_behind);

    std::vector<Made> made_;
    std::array<std::uint8_t, 32> front_{};  // what each strength of a colour becomes, for these parts:
    int part_in_front_ = -1;
    int part_behind_ = -1;
};

}  // namespace platforms::psp
