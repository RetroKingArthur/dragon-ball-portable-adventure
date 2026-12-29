#pragma once
// The PSP's graphics chip draws the picture of 240 x 160 in its own memory; GuScreen enlarges it from there. Both are one list of commands.
#include "Backends/Renderer/PSPGU/ChipCanvas.hpp"
#include "Backends/Renderer/PSPGU/GuScreen.hpp"
#include "Engine/Renderer/Chip/ChipRenderer.hpp"
#include "Engine/Interfaces/Renderer.hpp"

namespace platforms::psp {

class GuRenderer final : public engine::Renderer {
public:
    explicit GuRenderer(GuScreen& screen) : screen_(screen) {}
    bool can_draw(const renderers::Frame& first) const override { return renderers::chip::ChipRenderer::can_draw(first); }
    // Begins the list; GuScreen::show_drawn() has to end it and gives it to the chip
    const renderers::Pixels* draw(renderers::FrameSource& source) override;

private:
    GuScreen& screen_;
    ChipCanvas canvas_{GuScreen::place_for_canvas};
    renderers::chip::ChipRenderer renderer_{canvas_};
};

}  // namespace platforms::psp
