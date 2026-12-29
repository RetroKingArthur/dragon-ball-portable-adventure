#include "Game/Enemies/Machines/IronBall.hpp"

#include "Game/Levels/Ground.hpp"
#include "Game/Things/Pictures/Puff.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int strike_number = 44;
constexpr int lands = 403;
constexpr int rolls = 601;

// By the slope below it, flat ground first
int speed_on(int slope, bool to_the_left) {
    constexpr std::array<int, 7> right{0x100, 0xe0, 0xc0, 0xa0, 0x1c0, 0x180, 0x140};
    constexpr std::array<int, 7> left{-0x100, -0x140, -0x180, -0x1c0, -0xa0, -0xc0, -0xe0};
    const auto way = static_cast<std::size_t>(slope >= 0 && slope < 7 ? slope : 0);
    return to_the_left ? left[way] : right[way];
}

}  // namespace

bool IronBall::enter() {
    set_up();
    it().flags.strikes = true;
    const bool is_left = it().variant == to_the_left;
    it().set_box(is_left ? Area{-24, -32, -8, 36} : Area{8, -32, 24, 36});
    if (!give_picture(100, {152, static_cast<std::uint8_t>(is_left ? 1 : 0)})) return false;
    if (it().variant == only_falls) {
        it().flags.goes_through = true;
        begin_to_fall();
    } else {
        constexpr std::uint32_t deep = 0x100;
        around_.make(std::make_unique<IronBallWall>(around_, &it(), (place().flags & deep) != 0));
        begin_to_roll();
    }
    return true;
}

void IronBall::watch_player() {
    const auto& [x, y, width, height] = place().area;
    it().flags.stays_when_far = opponent().body().is_at(place().x + x, place().y + y, width, height);
}

void IronBall::fall_faster() { it().speed.y = static_cast<std::int16_t>(std::min(it().speed.y + 64, 0x700)); }

void IronBall::begin_to_roll() {
    start(&IronBall::roll, std::nullopt);
    strike(strike_number);
    it().flags.repeats = it().flags.stays_when_far = true;
    it().nothing_from[ThingState::body_box] = 0x1fdff;
    it().flags.never_falls = false;
    if (it().variant != to_the_right) it().flags.looks_left = true;
    it().speed.x = static_cast<std::int16_t>(speed_on(0, it().flags.looks_left));
}

void IronBall::roll() {
    watch_player();
    ++it().timer;
    if (!it().contact.ground) {
        if (!around_.ground_around(it()).wall_ahead(it().body(), -64, it().bottom + 4)) return begin_to_fall();
        it().speed.y = 0;
    } else {
        constexpr Puff::From foot{24, 36};
        if (it().timer % 8 == 0) {
            around_.shake(2);
            puff(around_, it(), foot, Puff::moving({69, 2}, {0, 112}, {0, -17}, around_));
        }
        if (it().timer % 16 == 0) debris(around_, it(), foot, Debris::Kind::any_of_three, Debris::Start::flies_up);
        if (it().timer % 64 == 0) around_.play(rolls);
    }
    it().speed.x = static_cast<std::int16_t>(speed_on(around_.ground_around(it()).slope_below(it().body()), it().flags.looks_left));
}

void IronBall::begin_to_fall() {
    start(&IronBall::fall, 0);
    strike(strike_number);
    it().flags.never_falls = true;
    it().speed.x = 0;
    around_.shake(0);
}

void IronBall::fall() {
    fall_faster();
    watch_player();
    if (it().place.y >> 8 >= around_.bottom()) it().flags.stays_when_far = false;
    if (it().variant == only_falls || !it().contact.ground) return;
    around_.shake(4);
    begin_to_bounce();
}

void IronBall::begin_to_bounce() {
    start(&IronBall::bounce, 0);
    strike(strike_number);
    it().flags.never_falls = it().flags.stays_when_far = true;
    it().set_speed(0, -0x200);
    around_.play(lands);
}

void IronBall::bounce() {
    watch_player();
    fall_faster();
    if (!it().contact.ground) return;
    around_.shake(3);
    around_.play(lands);
    it().speed.y = 0;
    begin_to_roll();
}

bool IronBallWall::enter() {
    begin_as_look();
    me().set_box({-32, -34, 32, static_cast<std::int16_t>(is_deep_ ? 52 : 40)});
    me().flags.stays_when_far = me().flags.is_still = me().flags.hidden = me().flags.never_falls = me().flags.goes_through = me().flags.goes_with_owner = true;
    return true;
}

void IronBallWall::behave() {
    if (owner() == nullptr)
        me().flags.gone = true;
    else
        around_.add_solid(me());
}

}  // namespace game
