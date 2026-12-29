#pragma once
// Whoever turns what the game wants to see (Frame.hpp) into a picture. Each machine chooses its renderers and hands them over with its other parts.
#include "Engine/Renderer/Frame/Frame.hpp"

namespace engine {

class Renderer {
public:
    virtual ~Renderer() = default;
    // The first line decides. Whoever cannot draw everything needs another one behind him: see ChipOrSoftware
    virtual bool can_draw(const renderers::Frame&) const { return true; }
    // The finished picture. It stays as it is until the one after the next is drawn, because the machine may still be reading it.
    // Null: it lies in the memory of the graphics chip, and only the screen of the same machine can show it (Screen::show_drawn).
    virtual const renderers::Pixels* draw(renderers::FrameSource& source) = 0;
};

}  // namespace engine
