#pragma once
// The graphics chip draws the picture, and another renderer the few that a chip cannot draw.
#include "Engine/Renderer/Frame/FirstAgain.hpp"
#include "Engine/Interfaces/Renderer.hpp"

namespace renderers {

class ChipOrSoftware final : public engine::Renderer {
public:
    ChipOrSoftware(engine::Renderer& chip, engine::Renderer& software) : chip_(chip), software_(software) {}
    const Pixels* draw(FrameSource& source) override {
        FirstAgain lines(source);
        return (chip_.can_draw(lines.first()) ? chip_ : software_).draw(lines);
    }

private:
    engine::Renderer& chip_;
    engine::Renderer& software_;
};

}  // namespace renderers
