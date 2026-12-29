#pragma once
// The colours of a thing change for a while, or as long as it does something.
#include "Game/Things/Surroundings.hpp"
#include "Game/Things/ThingData.hpp"

namespace game {

class ColourFlicker final : public Screen {
public:
    // `until_stopped`: a palette has only one of these at a time
    enum class Kind : std::uint8_t { until_stopped, once };
    ColourFlicker(Surroundings& around, const ThingState& thing, const Flicker& how, Kind kind);
    ~ColourFlicker() override;

    void begin() override { load(0); }
    bool step(const Input& input) override;
    Kind kind() const { return kind_; }

private:
    void load(std::size_t row);

    Surroundings& around_;
    ThingName thing_;
    int palette_;
    const Flicker& how_;
    Kind kind_;
    std::size_t row_ = 0;
    int time_ = 0;
};

void flicker(Surroundings& around, const ThingState& thing, const Flicker& how, ColourFlicker::Kind kind);
// It ends with the next row
void stop_flicker(Surroundings& around, const ThingState& thing);

}  // namespace game
