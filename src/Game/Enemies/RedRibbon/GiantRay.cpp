#include "Game/Enemies/RedRibbon/GiantRay.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int pictures = 143;

}  // namespace

bool GiantRay::enter() {
    constexpr engine::AnimationName picture{pictures, 19};
    constexpr int number = 94;
    begin_as_shot();
    if (is_from_player()) {
        constexpr int more[]{-10, -5, 0, 10};
        me().sprite.set_up(ThingSprite::first_tile + 0x900, 11, picture, 2, {.priority = 2});
        strike(number, ThingState::strike_box, Power::own);
        std::int16_t& power = me().extra_power[ThingState::strike_box];
        power = in_16_bits((power >> 1) + (charge_ < 4 ? more[charge_] : 0));
    } else {
        const bool has_room = give_picture(16, picture, InOrder{17});
        strike(number);
        if (!has_room) return false;
    }
    me().flags.goes_through = me().flags.is_still = me().flags.never_falls = true;
    around_.shake(6);
    around_.play(313);
    return true;
}

void GiantRay::behave() {
    enum Look : std::uint8_t { begins = 19, burns = 20, ends = 21 };
    constexpr int half_screen = 120;
    const ThingState* const shooter = owner();
    if (shooter == nullptr) {
        me().flags.gone = true;
        return;
    }
    me().place = {(around_.camera().x + half_screen) * parts_of_pixel, shooter->place.y};
    me().count = in_16_bits(shooter->place.x >> 8);
    std::uint8_t& look = me().sprite.variant;
    if (look == begins && me().flags.ended) {
        look = burns;
        me().flags.repeats = true;
    } else if (look == burns && me().timer > 32) {
        look = ends;
        me().flags.repeats = false;
    } else if (look == ends && me().flags.ended) {
        me().flags.gone = true;
        return;
    }
    if (me().flags.strikes && me().timer % 8 == 0) me().flags.has_struck = false;
    if (me().timer > 2) {
        // From the shooter to the edge of the screen
        const int from = std::clamp((shooter->place.x - me().place.x) >> 8, -127, 127);
        const int edge = me().ahead(-half_screen);
        me().set_picture_box(ThingState::strike_box, {std::min(from, edge), -8, std::max(from, edge), 8});
    }
    ++me().timer;
}

// The same picture again and again, to the edge of the screen
void GiantRay::draw() {
    constexpr int length = 32;
    const int side = -me().side();
    animate();
    int x = me().count;
    do {
        x += side * length;
        show_at({x * parts_of_pixel, me().place.y - 0x1000});
    } while (side > 0 ? me().sprite.x < 240 : me().sprite.x > 0);
}

}  // namespace game
