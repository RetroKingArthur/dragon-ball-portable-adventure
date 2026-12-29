#include "Game/Outcome/PointsPanel.hpp"

#include "Game/Texts/SmallDigits.hpp"

#include <array>

namespace game {

PointsPanel::PointsPanel(const ScreenTools& tools, Counts counts) : tools_(tools) {
    constexpr int most_seconds = 10'000;
    const LevelStatus status = tools.stage.level_status();
    points_ = small_digits::without_sign(small_digits::of(small_digits::limit_points(status.points), 8));
    small_digits::drop_zeros(points_, 1);
    if (counts == Counts::points) {
        points_.push_back(0);
        small_digits::drop_zeros(points_, 1);
    } else {
        points_x_ += small_digits::width;
    }
    const bool fits = status.seconds >= 0 && status.seconds <= most_seconds;
    time_ = small_digits::without_sign(small_digits::of(static_cast<std::uint32_t>(fits ? status.seconds : most_seconds - 1), 4));
    small_digits::drop_zeros(time_, 3);
}

void PointsPanel::begin() {
    engine::Sprite all_tiles{.animation = {69, 0}, .place = small_digits::place, .palette = small_digits::palette};
    tools_.animator.step(all_tiles);
    digit_ = {.animation = {78, 0}, .frame = 0, .palette = small_digits::palette};
}

bool PointsPanel::step(const Input&) {
    constexpr int x = 8;
    constexpr int time_y = 8;
    draw(points_, points_x_, 16);
    draw(time_, x + small_digits::width, time_y);
    constexpr std::array sign{small_digits::clock_sign};
    draw(sign, x, time_y);
    return true;
}

void PointsPanel::draw(std::span<const int> digits, int x, int y) {
    digit_.y = static_cast<std::int16_t>(y);
    for (const int value : digits) {
        digit_.place = small_digits::place_of(value);
        digit_.x = static_cast<std::int16_t>(x);
        tools_.sprites.show(digit_);
        x += small_digits::width;
    }
}

}  // namespace game
