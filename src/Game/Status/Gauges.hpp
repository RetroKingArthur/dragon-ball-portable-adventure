#pragma once
// The bars of health, and the gauge for the energy of the wave.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Status/Course.hpp"

#include <array>
#include <vector>

namespace game {

// A bar in several colours, one over the other: when one is empty the next one below it is seen
class HealthGauge {
public:
    static constexpr int cell = 8;  // pixels
    // `level`: how many whole bars are below this one. In each cell the number of its tile.
    static std::vector<int> cells(int pixels, int level, int count);
};

// Up to five cells
class EnergyGauge {
public:
    EnergyGauge(const engine::Assets& assets, engine::Display& display);

    // Follows the player. True when a cell has become full
    bool step(const LevelCourse::Player& player);
    void set(int energy) { energy_ = energy; }
    // It shines, because somebody was hit
    void shine() { bright_ = 3; }
    void draw(const LevelCourse::Player& player, int steps, bool everything);
    // While it flashes after a cell became full
    bool flashing() const { return flash_ != 0; }
    bool flash() { return --flash_ != 0; }

private:
    static constexpr int cell = 256;
    static constexpr int most_cells = 5;
    void put_tile(int tile);
    void draw_cells(int cells, bool everything);
    void draw_charging(const LevelCourse::Player& player, int steps);
    void step_charging(int charging);

    engine::Display& display_;
    std::vector<std::uint8_t> tiles_;
    std::array<std::vector<std::uint8_t>, 4> full_;  // for one cell to four
    int next_ = 0;  // where the next tile goes
    int energy_ = 0;
    int energy_drawn_ = 0;
    int charging_ = 0;
    int charging_drawn_ = 0;
    int charging_blinks_ = 0;
    int bright_ = 0;
    int flash_ = 0;
};

}  // namespace game
