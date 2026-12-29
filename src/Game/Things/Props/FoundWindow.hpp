#pragma once
// The window that opens when something new was found. Everybody stops until it is closed.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Things/Surroundings.hpp"

namespace game {

class FoundWindow final : public Screen {
public:
    // `open` is false when it has gone
    FoundWindow(Surroundings& around, const PlacedState& thing, const ThingPlace& what, std::shared_ptr<bool> open);
    ~FoundWindow() override;

    void begin() override;
    bool step(const Input& input) override;

private:
    void give_points();
    // The thing flies there first
    bool has_arrived();
    void close();

    Surroundings& around_;
    engine::Picture picture_;
    ThingName thing_;
    ThingPlace what_;
    std::shared_ptr<bool> open_;
    int steps_ = 0;
    std::uint16_t held_ = 0;
};

}  // namespace game
