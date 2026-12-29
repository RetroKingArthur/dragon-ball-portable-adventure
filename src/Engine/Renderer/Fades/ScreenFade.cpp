#include "Engine/Renderer/Fades/ScreenFade.hpp"

namespace engine {

void ScreenFade::begin(Way way) {
    constexpr std::int16_t out_speed = 0x400;
    constexpr std::int16_t in_speed = -0x200;
    const bool goes_out = way == Way::to_black || way == Way::to_white;
    *this = {};
    layers = Display::everything;
    flags = static_cast<std::uint8_t>((way == Way::to_white || way == Way::from_white ? white : 0) | (goes_out ? stays : 0));
    speed = goes_out ? out_speed : in_speed;
    (goes_out ? target : level) = full;
    wait = goes_out ? 0 : 6;
}

void ScreenFade::show(Display& display) const {
    constexpr int most = 31;
    display.shade((flags & white) != 0 ? Display::Shade::white : Display::Shade::black, layers & Display::everything, level >> 8 & most);
}

bool ScreenFade::step(Display& display) {
    if ((flags & over) != 0) return false;
    show(display);
    if ((flags & stays) == 0 && has_arrived()) flags |= over;
    if (wait > 0) {
        --wait;
        return true;
    }
    level = static_cast<std::int16_t>(level + speed);
    if (speed < 0 && level < target) level = 0;  // whatever the target is
    if (speed >= 0 && level > target) level = target;
    return true;
}

}  // namespace engine
