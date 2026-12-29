#pragma once
// Draws the picture in its original size, every pixel as the original shows it. Slow, but it can draw everything.
#include "Backends/Renderer/Software/Pages.hpp"
#include "Engine/Interfaces/Renderer.hpp"

namespace renderers {

void draw_exact(FrameSource& source, Pixels& out);
void draw_exact_line(const Frame& picture, int y, std::span<Colour> out);

class ExactRenderer final : public engine::Renderer {
public:
    const Pixels* draw(FrameSource& source) override {
        Pixels& out = pages_.next();
        draw_exact(source, out);
        return &out;
    }

private:
    Pages pages_;
};

}  // namespace renderers
