#pragma once
// Two effects that run beside a small game: a palette of the sprites that glows, and the level that gets darker behind the result.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Screens/Screen.hpp"

#include <array>

namespace game {

// The colours go to those of another palette and back again, for ever
class PaletteGlow final : public Screen {
public:
    struct Setting {
        int change = 0;  // steps for the way there, and for the way back
        int hold = 0;
        int rest = 0;
        int palette = 0;
        int bright = 0;
        int normal = 0;  // looks as the first one did at the start
    };
    PaletteGlow(engine::Palettes& palettes, const Setting& setting) : palettes_(palettes), setting_(setting) {}

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, there, hold, back, rest };
    static constexpr std::size_t colours = 16;
    struct Way {
        std::array<int, 3> now{};  // red, green and blue in quarters
        std::array<int, 3> by{};
    };

    void go_to(int palette);
    void move();

    engine::Palettes& palettes_;
    Setting setting_;
    State state_ = State::start;
    int time_ = 0;
    std::array<Way, colours> ways_{};
};

class DarkerLevel final : public Screen {
public:
    explicit DarkerLevel(engine::Display& display) : display_(display) {}
    void begin() override;
    bool step(const Input& input) override;

private:
    engine::Display& display_;
    int level_ = 0;  // in 1/256 of a sixteenth
    int time_ = 0;
};

}  // namespace game
