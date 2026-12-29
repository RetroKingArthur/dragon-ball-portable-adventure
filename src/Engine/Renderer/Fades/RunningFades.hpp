#pragma once
// Fades that run by themselves, whoever has started them. Until the next step they can still be changed.
#include "Engine/Renderer/Fades/ColourFades.hpp"
#include "Engine/Renderer/Fades/ScreenFade.hpp"

namespace engine {

class RunningFades {
public:
    virtual ~RunningFades() = default;
    virtual ColourFade& start(int number, ColourFades::Way way) = 0;
    // In place of the one that runs
    virtual ScreenFade& start(ScreenFade::Way way) = 0;
};

}  // namespace engine
