#include "Game/SmallGames/NumberDisplay.hpp"

#include "Game/Texts/SmallDigits.hpp"

#include <algorithm>

namespace game {

NumberDisplay::~NumberDisplay() {
    for (const std::uint32_t place : places_) tools_.sprite_room.give_back(place);
}

void NumberDisplay::add(engine::Sprite& sprite, int tiles, engine::Sprite look) {
    places_.push_back(tools_.sprite_room.take(tiles));
    sprite = look;
    sprite.place = places_.back();
    tools_.animator.step(sprite);
}

void NumberDisplay::begin() {
    constexpr int far_above = 32;
    add(clock_, 16, {.animation = {62, 70}, .x = 104, .order = 1, .palette = 15});
    for (std::size_t i = 0; i < seconds_.size(); ++i)
        add(seconds_[i], 2, {.animation = {62, 12}, .x = static_cast<std::int16_t>(113 + 7 * static_cast<int>(i)), .y = 15, .palette = 15, .keeps_colours = true});
    if (!is_small())
        for (std::size_t i = 0; i < large_.size(); ++i)
            add(large_[i], 9, {.animation = {33, 0}, .x = static_cast<std::int16_t>(18 * static_cast<int>(i) - 56), .y = 8, .palette = 14});
    above_.fill(far_above);
    set_numbers();
}

void NumberDisplay::draw_again() {
    tools_.display.fill_map(0, 0, 0, 32, 32, 0);
    signs_.draw_again();
}

bool NumberDisplay::step(const Input&) {
    if (counts_in_) {
        count_in();
        draw();
        return true;
    }
    if (game_.cleared() && !said_clear_) {
        said_clear_ = true;
        signs_.show(Sign::clear);
    }
    set_numbers();
    draw();
    if (game_.seconds() == 0 && !said_time_up_) {
        said_time_up_ = true;
        arena_.flash();
        signs_.show(Sign::time_up);
        arena_.stop_player();
    }
    return true;
}

void NumberDisplay::count_in() {
    constexpr int ready = 32;
    constexpr int go = 96;
    constexpr int end = 112;
    ++time_;
    arena_.set_counting_in(true);
    if (time_ == ready) signs_.show(Sign::ready);
    if (time_ == go) {
        signs_.forget_all();
        signs_.show(Sign::go);
    }
    if (time_ == end) {
        arena_.set_counting_in(false);
        counts_in_ = false;
        signs_.hide_all();
        seconds_are_seen_ = true;
    }
    come_in();
}

void NumberDisplay::come_in() {
    constexpr int first = 8;
    constexpr int pause = 4;
    const int clock_comes = game_.counts_points() ? 44 : 30;
    const int clock_hurries = game_.counts_points() ? 52 : 112;
    for (std::size_t i = 0; i < above_.size(); ++i)
        if (time_ > first + pause * static_cast<int>(i)) above_[i] >>= 1;
    for (const int start : {clock_comes, clock_hurries})
        if (time_ > start) clock_y_ >>= 1;
    if (clock_y_ == -1) seconds_are_seen_ = true;
}

void NumberDisplay::set_numbers() {
    constexpr int first_digit = 12;  // variant of the animation
    const auto show = [&](engine::Sprite& sprite, int variant) {
        sprite.animation.variant = static_cast<std::uint8_t>(variant);
        tools_.animator.step(sprite);
    };
    show(seconds_[0], first_digit + game_.seconds() / 10);
    show(seconds_[1], first_digit + game_.seconds() % 10);
    if (is_small()) return;
    const auto digits = small_digits::of(static_cast<std::uint32_t>(game_.number()), large_count);
    for (std::size_t i = 0; i < large_.size(); ++i) {
        large_[i].animation.variant = static_cast<std::uint8_t>(digits[i]);
        if (!moves_seen_only()) tools_.animator.step(large_[i]);
    }
}

void NumberDisplay::draw() {
    if (!game_.in_story()) draw_time();
    if (is_small())
        draw_small();
    else
        draw_large();
}

void NumberDisplay::draw_time() {
    constexpr int seconds_below = 15;
    constexpr int blink = 8;
    constexpr int tick_sound = 600;
    clock_.y = static_cast<std::int16_t>(clock_y_);
    tools_.sprites.show(clock_);
    if (game_.clock_stands()) {
        if ((arena_.steps() & blink) == 0) return;
        if (arena_.steps() % blink == 0) tools_.sound.start_effect(tick_sound);
    }
    if (!seconds_are_seen_) return;
    for (engine::Sprite& digit : seconds_) {
        digit.y = static_cast<std::int16_t>(clock_y_ + seconds_below);
        tools_.sprites.show(digit);
    }
}

void NumberDisplay::draw_large() {
    constexpr int y = 8;
    bool began = false;
    for (std::size_t i = 0; i < large_.size(); ++i) {
        began = began || large_[i].animation.variant != 0 || i + 1 == large_.size();
        if (!began) continue;
        large_[i].y = static_cast<std::int16_t>(y - above_[i]);
        if (moves_seen_only()) tools_.animator.step(large_[i]);
        tools_.sprites.show(large_[i]);
    }
}

void NumberDisplay::draw_small() {
    constexpr int x = 172;
    constexpr int y = 1;
    constexpr std::size_t always_shown = 4;
    const auto digits = small_digits::without_sign(small_digits::of(small_digits::limit_points(static_cast<std::uint32_t>(game_.number())), small_count));
    engine::Sprite sprite{.animation = {78, 0}, .frame = 0, .priority = 2, .palette = small_digits::palette};
    bool began = false;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        began = began || digits[i] != 0 || i >= always_shown;
        if (!began) continue;
        sprite.place = small_digits::place_of(digits[i]);
        sprite.x = static_cast<std::int16_t>(x + static_cast<int>(i) * small_digits::width);
        sprite.y = static_cast<std::int16_t>(y - above_[i]);
        tools_.sprites.show(sprite);
    }
}

}  // namespace game
