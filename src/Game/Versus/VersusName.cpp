#include "Game/Versus/VersusName.hpp"

#include <algorithm>

namespace game {

VersusName::VersusName(const ScreenTools& tools, const FighterLook& look, Side side, const bool& name_is_seen, std::uint32_t tiles)
    : sprites_(tools, tiles), side_(side), name_is_seen_(name_is_seen), x_(side == Side::left ? -120 : 360) {
    name_ = sprites_.add(look.name);
    plate_ = sprites_.add(MenuLayout(tools.assets, "versus-names").sprite("plates", static_cast<int>(side)));
}

bool VersusName::step(const Input&) {
    if (!is_ready_) {
        is_ready_ = true;
        return true;
    }
    move();
    const int y = side_ == Side::left ? 125 : 34;
    if (name_is_seen_) sprites_.show(name_, x_, y - 1);
    sprites_.show(plate_, x_, y + 1);
    return true;
}

void VersusName::move() {
    constexpr int speed = 16;
    constexpr int left_end = 46;
    constexpr int right_end = 193;
    if (side_ == Side::right) {
        x_ = std::max(x_ - speed, right_end);
        return;
    }
    x_ = std::min(x_ + speed, left_end);
}

}  // namespace game
