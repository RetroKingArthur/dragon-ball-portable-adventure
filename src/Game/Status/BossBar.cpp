#include "Game/Status/BossBar.hpp"

#include "Game/Status/Gauges.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int background = 0;
constexpr int tile_size = 32;
constexpr int column = 16;
constexpr int row = 1;

}  // namespace

BossBar::BossBar(const ScreenTools& tools, LevelCourse& course, BossBars& bars, LevelCourse::Somebody boss, int scale)
    : tools_(tools), course_(course), bars_(bars), boss_(boss), scale_(scale), frame_(tools.assets.picture("status/boss")),
      tiles_(tools.assets.picture("status/health").tiles) {
    constexpr int first_tile = 0x23a;
    constexpr int mirrored = 0x400;
    frame_.move_tiles(first_tile);
    // The bar becomes empty from the left
    const auto bar = std::span(frame_.map).subspan(static_cast<std::size_t>(frame_.width) + 1, cell_count);
    for (std::uint16_t& cell : bar) cell |= mirrored;
}

int BossBar::length_of(int health) const {
    if (health <= 0) return 0;
    const std::int32_t length = health * scale_;
    return (length >> 16) + ((length & 0xff) != 0 ? 1 : 0);
}

bool BossBar::step(const Input&) {
    if (!there_) {
        appear();
        return true;
    }
    if (course_.condition(boss_).gone) {
        bars_.one_has_gone = true;
        tools_.display.fill_map(background, column, row, frame_.width, frame_.height, 0);
        return false;
    }
    if (bars_.one_has_gone) {
        bars_.one_has_gone = false;
        if (bars_.seen() == nullptr) bars_.show(this);
        bars_.seen()->draw_frame();
        if (bars_.seen() == this) set_cells();
    }
    set_cells();
    follow();
    return true;
}

void BossBar::appear() {
    constexpr int pause = 8;
    if (wait_ < pause) {
        ++wait_;
        return;
    }
    if (course_.shows_nothing()) return;
    bars_.one_has_gone = false;
    length_ = length_shown_ = length_of(course_.condition(boss_).health);
    if (bars_.seen() != nullptr) bars_.seen()->draw_frame();
    set_cells();
    follow();
    if (bars_.seen() != nullptr) bars_.seen()->draw_cells();
    there_ = true;
}

void BossBar::follow() {
    const LevelCourse::Condition boss = course_.condition(boss_);
    length_ = length_of(boss.health);
    const bool changes = length_shown_ != length_;
    if (changes && !changing_) bars_.show(this);
    changing_ = changes;
    // Not before nobody hits it any more
    if (!changes || (boss.hits != 0 && length_ > 0)) return;
    if (length_shown_ > length_)
        length_shown_ = std::max(length_shown_ - std::max((length_shown_ - length_) >> 3, 1), 0);
    else
        length_shown_ = length_;
}

void BossBar::set_cells() {
    if (bars_.seen() != this) return;
    constexpr int whole = cell_count * HealthGauge::cell;
    constexpr int most_levels = 3;
    const bool blinks = length_shown_ != length_ && (course_.steps() & 2) != 0;
    const int length = blinks ? length_ : length_shown_;
    const int level = std::clamp((length - 1) / whole, 0, most_levels);
    cells_ = HealthGauge::cells(length - level * whole, level, cell_count);
}

void BossBar::draw_frame() const { tools_.display.show_rows(frame_, background, 0, frame_.height, column, row); }

void BossBar::draw_cells() const {
    constexpr int last_tile = 0x254;  // the first cell is the one at the right
    for (int i = 0; i < cell_count; ++i)
        tools_.display.load_tiles(background, std::span(tiles_).subspan(static_cast<std::size_t>(cells_[static_cast<std::size_t>(i)] * tile_size), tile_size),
                                  (last_tile - i) * tile_size);
}

}  // namespace game
