#include "Game/Things/Props/Unseen.hpp"

#include <algorithm>

namespace game {

bool HurtingPlace::enter() {
    set_up();
    it().flags.strikes = true;
    start(&HurtingPlace::rest_after_hit, std::nullopt);
    it().flags.is_still = it().flags.goes_through = true;
    const auto edge = [](int value) { return std::clamp(value, -127, 127); };
    const auto& [x, y, width, height] = place().area;
    const auto [left, right] = std::minmax({edge(x - 4), edge(x + width - 4)});
    const auto [top, bottom] = std::minmax({edge(y - 8), edge(y + height)});
    it().set_picture_box(ThingState::strike_box, {left, top, right, bottom});
    strike(it().variant != 0 ? 81 : 80);
    return true;
}

void HurtingPlace::rest_after_hit() {
    constexpr int steps = 20;
    if (it().timer != 0) {
        if (--it().count > 0) return;
        it().timer = 0;
        it().flags.has_struck = false;
    } else if (it().flags.has_struck) {
        it().timer = 1;
        it().count = steps;
    }
}

bool WaySign::enter() {
    set_up();
    start(&WaySign::wait_for_player, 0);
    it().flags.hidden = it().flags.is_still = it().flags.goes_through = it().flags.no_hits = it().flags.never_falls = true;
    return true;
}

void WaySign::wait_for_player() {
    const auto& [x, y, width, height] = place().area;
    if (!opponent().shows_in((it().place.x >> 8) + x, (it().place.y >> 8) + y, width, height)) return;
    const auto is = [&](Flag flag) { return (place().flags & flag) != 0; };
    around_.show_sign(is(to_the_left) ? StatusSign::go_left : is(only_alert) ? StatusSign::alert : StatusSign::go_right);
    it().health = 0;
    it().flags.gone = true;
}

}  // namespace game
