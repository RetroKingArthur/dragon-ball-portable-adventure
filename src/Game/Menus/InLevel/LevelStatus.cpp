#include "Game/Menus/InLevel/LevelStatus.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr std::uint8_t from_level_choice = 1;  // of Save::map_reason
constexpr int krillin = 1;

}  // namespace

void LevelStatusPanel::load_sprites() {
    hand_ = sprites_.add(layout_.sprite("hand"));
    sprites_.add_all(entries_, layout_, "entries");
    points_sign_ = sprites_.add(layout_.sprite("points_sign"));
    sprites_.add_all(lives_digits_, layout_, "lives");
    sprites_.add_all(points_digits_, layout_, "points");
    face_ = sprites_.add(layout_.sprite("face"));
    lives_sign_ = sprites_.add(layout_.sprite("lives_sign"));
    load_face();
}

void LevelStatusPanel::load_face() {
    const bool is_krillin = tools_.stage.level_status().character == krillin;
    face_.animation = is_krillin ? engine::AnimationName{161, 1} : engine::AnimationName{195, 12};
    face_.palette = is_krillin ? 10 : 0;
    sprites_.animate(face_);
}

void LevelStatusPanel::read_numbers() {
    constexpr std::uint32_t too_many = 100'000'000;
    const int lives = tools_.saves.now().lives;
    lives_ = {lives / 10, lives % 10};

    std::uint32_t points = std::min(tools_.stage.level_status().points, too_many - 1);
    points_[0] = static_cast<int>(points / 10'000'000);
    points %= 10'000'000;
    for (std::size_t i = 7; i > 0; --i, points /= 10) points_[i] = static_cast<int>(points % 10);
    points_[8] = 0;  // points are counted in tens
}

void LevelStatusPanel::draw(bool chosen) {
    if (chosen) {
        const MenuPlace at = layout_.place("hand", static_cast<int>(entry_));
        sprites_.show(hand_, at.x + (tools_.saves.now().map_reason == 0 ? 40 : 0), at.y);
    }
    draw_entries();
    draw_lives();
    draw_points();
}

void LevelStatusPanel::draw_entries() {
    constexpr int y = 12;
    const auto draw = [&](Entry entry, int x) {
        engine::Sprite& text = entries_[static_cast<std::size_t>(entry)];
        text.palette = entry == entry_ ? 5 : 6;
        sprites_.show(text, x, y);
    };
    draw(Entry::back_to_level, tools_.saves.now().map_reason == from_level_choice ? 80 : 120);
    if (can_change_entry()) draw(Entry::character, 161);
}

void LevelStatusPanel::draw_digit(engine::Sprite& sprite, int value, int x) {
    constexpr int zero = 16;
    sprite.animation.variant = static_cast<std::uint8_t>(zero + value);
    sprites_.animate_and_show(sprite, x, 34);
}

void LevelStatusPanel::draw_lives() {
    sprites_.show(face_, 43, tools_.stage.level_status().character == krillin ? 39 : 30);
    sprites_.show(lives_sign_, 61, 33);
    for (std::size_t i = 0; i < lives_.size(); ++i) draw_digit(lives_digits_[i], lives_[i], 71 + static_cast<int>(i) * 8);
}

void LevelStatusPanel::draw_points() {
    constexpr std::size_t always_shown = 4;  // from this digit on
    std::size_t first = 0;
    while (first < always_shown && points_[first] == 0) ++first;
    for (std::size_t i = first; i < points_.size(); ++i) draw_digit(points_digits_[i], points_[i], 136 + static_cast<int>(i) * 8);
    sprites_.show(points_sign_, 104 + static_cast<int>(first) * 8, 34);
}

}  // namespace game
