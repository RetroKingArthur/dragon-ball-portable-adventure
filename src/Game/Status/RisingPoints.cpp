#include "Game/Status/RisingPoints.hpp"

#include "Game/Texts/SmallDigits.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int above = 8;  // pixels

}  // namespace

void RisingPoints::add(Number number, int value) {
    constexpr int most = 9999;
    const auto digits = small_digits::without_sign(small_digits::of(static_cast<std::uint32_t>(value > most + 1 ? most : std::max(value, 0)), number.digits.size()));
    std::ranges::copy(digits, number.digits.begin());
    numbers_[next_] = number;
    next_ = (next_ + 1) % numbers_.size();
}

void RisingPoints::show_hit(Body::Pair place, int beside, int down, int value, bool short_time, bool is_player) {
    add({.place = {place.x - beside * parts_of_pixel, place.y + (down - above) * parts_of_pixel}, .speed = 256, .digits = {},
         .time = (short_time ? 6 : 10) + (is_player ? 8 : 0), .is_hit = true, .goes_on = course_.stands_still(), .in_front = false},
        value);
}

void RisingPoints::show_won(Body::Pair place, int beside, int down, int value, bool in_front) {
    add({.place = {place.x + beside * parts_of_pixel, place.y + (down - above) * parts_of_pixel}, .speed = -576, .digits = {}, .time = 28, .is_hit = false,
         .goes_on = in_front, .in_front = in_front},
        value);
}

bool RisingPoints::step(const Input&) {
    for (Number& number : numbers_) {
        if (number.time == 0) continue;
        if (number.goes_on || !course_.stands_still()) move(number);
        draw(number);
    }
    return true;
}

void RisingPoints::move(Number& number) const {
    constexpr int fastest = -64;
    --number.time;
    if (!number.is_hit)
        number.speed += 16;
    else if (number.speed >= fastest)
        number.speed -= 32;
    number.place.y += number.speed;
}

void RisingPoints::draw(const Number& number) const {
    constexpr int hit_palette = 3;
    const Body::Pair corner = around_.corner();
    engine::Sprite sprite{.animation = {78, 0}, .frame = 0, .order = number.is_hit ? 3 : 0, .priority = number.in_front ? 0 : 1,
                          .palette = number.is_hit ? hit_palette : small_digits::palette, .keeps_tiles = true, .keeps_colours = true};
    const auto put = [&](int digit, int column) {
        sprite.place = small_digits::place_of(digit);
        sprite.x = static_cast<std::int16_t>(((number.place.x + (column - 2) * small_digits::width * parts_of_pixel) >> 8) - corner.x);
        sprite.y = static_cast<std::int16_t>((number.place.y >> 8) - corner.y);
        tools_.sprites.show(sprite);
    };
    const int count = static_cast<int>(number.digits.size());
    int first = 0;
    while (first < count && number.digits[static_cast<std::size_t>(first)] == 0) ++first;
    for (int i = first; i < count; ++i) put(number.digits[static_cast<std::size_t>(i)], i);
    if (!number.is_hit) put(0, count);
}

}  // namespace game
