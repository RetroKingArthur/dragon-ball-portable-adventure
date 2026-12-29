#include "Game/Status/Gauges.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int tile_size = 32;
constexpr int gauge_place = 0x230 * tile_size;  // of its tiles

}  // namespace

std::vector<int> HealthGauge::cells(int pixels, int level, int count) {
    constexpr int tiles_of_level = cell + 1;
    std::vector<int> result;
    for (int i = 1; i <= count; ++i) result.push_back(level * tiles_of_level + std::clamp(i * cell - pixels, 0, cell));
    return result;
}

EnergyGauge::EnergyGauge(const engine::Assets& assets, engine::Display& display) : display_(display), tiles_(assets.picture("status/energy").tiles) {
    for (std::size_t i = 0; i < full_.size(); ++i) full_[i] = assets.picture("status/energy-full-" + std::to_string(i + 1)).tiles;
}

void EnergyGauge::put_tile(int tile) {
    display_.load_tiles(0, std::span(tiles_).subspan(static_cast<std::size_t>(tile * tile_size), tile_size), next_);
    next_ += tile_size;
}

bool EnergyGauge::step(const LevelCourse::Player& player) {
    constexpr int speed = 32;
    const int before = energy_;
    if (energy_ > player.energy)
        energy_ = player.energy;
    else if (energy_ < player.energy && flash_ == 0)
        energy_ = std::min(energy_ + speed, player.energy);
    const bool one_more = energy_ > before && before / cell < std::min(energy_ / cell, most_cells - 1);
    if (one_more) flash_ = 8;
    step_charging(player.charging);
    return one_more;
}

void EnergyGauge::step_charging(int charging) {
    if (charging_ > charging)
        charging_ = std::max(charging_ - std::max((charging_ - charging) >> 2, 1), 0);
    else
        charging_ = charging;
}

void EnergyGauge::draw(const LevelCourse::Player& player, int steps, bool everything) {
    next_ = gauge_place;
    const int cells = std::min(player.cells, most_cells);
    if (cells <= 0) return;
    if (!everything && flash_ != 0 && cells < most_cells) return display_.load_tiles(0, full_[static_cast<std::size_t>(cells - 1)], gauge_place);
    draw_cells(cells, everything);
    draw_charging(player, steps);
}

void EnergyGauge::draw_cells(int cells, bool everything) {
    constexpr int left_end = 0;
    constexpr int right_end = 1;
    constexpr int bright_cell[]{17, 26};
    constexpr int empty_cell = 27;  // then come seven that are more and more full, two tiles for each
    const auto put_cell = [&](int full) {
        put_tile(empty_cell + 2 * full);
        put_tile(empty_cell + 2 * full + 1);
    };
    const auto put_bright = [&] {
        for (const int tile : bright_cell) put_tile(tile);
    };
    // One that is just full is still shown as the last step before that
    int rest = energy_ + 1;
    if (rest % cell == 0) --rest;

    if (everything)
        put_tile(left_end);
    else
        next_ += tile_size;
    if (!everything && energy_drawn_ == rest && bright_ == 0) return;
    if (!everything && bright_ != 0) --bright_;
    for (int i = 0; i < cells; ++i) {
        rest -= cell;
        const bool part = rest < 0 && rest > -cell;
        if (everything ? rest >= 0 : part && bright_ != 0)
            put_bright();
        else
            put_cell(part ? 7 - (-rest >> 5) : 0);
    }
    if (everything) put_tile(right_end);
}

// What is charged for the next wave, over the full cells
void EnergyGauge::draw_charging(const LevelCourse::Player& player, int steps) {
    constexpr int pixels = 16;  // of a cell
    constexpr int outline = 9;  // then the left half, more and more empty
    constexpr int right_half = 18;
    constexpr int empty_right_half = 26;
    energy_drawn_ = energy_ + 1;
    if (energy_drawn_ % cell == 0) energy_drawn_ = energy_;

    int charged = charging_ >> 4;
    const bool full = charging_ == player.energy / cell * cell;
    if (!full && charging_drawn_ < 3 * pixels && charged / pixels > charging_drawn_ / pixels) charging_blinks_ = 4;
    charging_drawn_ = charged;
    if (charging_blinks_ != 0 && --charging_blinks_ != 0) charged = 0;
    if (full && (steps & 2) != 0) charged = 0;

    next_ = gauge_place + tile_size;
    for (int i = 1; i <= energy_drawn_ / cell; ++i) {
        const int empty = std::clamp(i * pixels - charged, 0, pixels);
        put_tile(outline + std::max(empty - pixels / 2, 0));
        put_tile(empty > pixels / 2 ? empty_right_half : right_half + empty);
    }
}

}  // namespace game
