#pragma once
#include "Engine/Renderer/Frame/Frame.hpp"

namespace renderers {

// The first line was already taken to look at it; it comes once more, then the others follow
class FirstAgain final : public FrameSource {
public:
    explicit FirstAgain(FrameSource& rest) : rest_(rest), first_(rest.line(0)) {}
    const Frame& first() const { return first_; }
    const Frame& line(int y) override { return y == 0 ? first_ : rest_.line(y); }
    PictureMemory tile_memory() override { return rest_.tile_memory(); }

private:
    FrameSource& rest_;
    Frame first_;
};

}  // namespace renderers
