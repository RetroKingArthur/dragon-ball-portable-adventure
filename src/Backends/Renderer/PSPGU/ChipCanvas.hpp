#pragma once
// The graphics chip of the PSP as a canvas: the picture of 240 x 160 is drawn in the chip's own memory, and enlarged from there.
#include "Backends/Renderer/PSPGU/MixedPalettes.hpp"
#include "Engine/Renderer/Chip/Canvas.hpp"

#include <memory>
#include <vector>

namespace platforms::psp {

class ChipCanvas final : public renderers::chip::Canvas {
public:
    static constexpr int row = 256;  // pixels of the chip's memory in a line of the picture
    // `place`: where in the chip's memory there is room for size() bytes
    explicit ChipCanvas(std::uint32_t place) : place_(place) {}
    static constexpr std::uint32_t size() { return 2 * bytes; }

    // Room for the list of commands, in bytes. The heaviest picture of the game was seen to need about half; one that needs more stays unfinished.
    static constexpr int room_for_commands = 256 * 1024;

    // What begins and ends a list of commands belongs to the screen; this comes in between
    void begin() override;
    void end() override;
    const void* picture() const;

    std::span<std::byte> memory(std::size_t size) override;
    void clear_depth() override;
    void set_area(const renderers::chip::Rect& area) override;
    void fill(renderers::Colour colour, bool marked) override;
    void use(const renderers::chip::Paint& paint) override;
    void draw(std::span<const renderers::chip::Corner> rectangles) override;
    void draw_turned(std::span<const renderers::chip::TurnedCorner> fan) override;

private:
    static constexpr std::uint32_t bytes = row * renderers::screen_height * 2;  // the picture, and as much for the depths

    static bool is_full();
    void use_texture(const renderers::chip::Texture& texture);
    void use_palette(const renderers::chip::Paint& paint);
    void use_marks(const renderers::chip::Paint& paint);
    void use_depth(renderers::chip::Paint::Depth depth);

    std::uint32_t place_;
    MixedPalettes mixed_;
    std::vector<std::unique_ptr<std::byte[]>> memory_;
    renderers::chip::Paint now_;  // as the chip was told last
    bool fresh_ = true;           // it was told nothing yet in this list
};

}  // namespace platforms::psp
