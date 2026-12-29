#pragma once
// Draws the same pixels as the exact renderer in a fraction of the time. Rare things (mosaic, windows in the form of a sprite) are left to the exact one.
#include "Backends/Renderer/Software/ExactRenderer.hpp"
#include "Backends/Renderer/Software/SpriteLine.hpp"
#include "Engine/Renderer/Frame/Windows.hpp"

namespace renderers {

// The work itself. All that it needs again and again is inside of it, so that it can lie in quicker memory.
class QuickLines {
public:
    void draw(FrameSource& source, Pixels& out);

private:
    void draw_line(const Frame& picture, int y, std::span<Colour, screen_width> out);
    template <class Pixel>
    void paint_layers(const Frame& picture, int y, const LinePart& part, quick::LayerLine<Pixel>& line) const;

    quick::SpriteLine sprites_;
    LineParts parts_{};
    quick::LayerLine<quick::Front> front_{};
    quick::LayerLine<quick::FrontAndBehind> both_{};
    std::array<Colour, 512> colours_{};  // both palettes, near to everything else that each pixel needs
};

class QuickRenderer final : public engine::Renderer {
public:
    // `quick_memory`: where the machine has some that is faster than the rest. When it is too small, the usual one is taken.
    explicit QuickRenderer(std::span<std::byte> quick_memory = {});
    ~QuickRenderer() override;
    QuickRenderer(const QuickRenderer&) = delete;
    QuickRenderer& operator=(const QuickRenderer&) = delete;
    const Pixels* draw(FrameSource& source) override;

private:
    std::byte* place_;
    QuickLines* lines_;
    Pages pages_;
};

}  // namespace renderers
