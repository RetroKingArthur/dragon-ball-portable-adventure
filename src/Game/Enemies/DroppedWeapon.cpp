#include "Game/Enemies/DroppedWeapon.hpp"

namespace game {

engine::AnimationName DroppedWeapon::look() const {
    switch (kind_) {
        case Kind::sword: return {100, 35};
        case Kind::pistol: return {100, 37};
        case Kind::large_sword: return {122, 16};
        default: return {81, 23};
    }
}

bool DroppedWeapon::enter() {
    const int tiles = kind_ == Kind::sword ? 12 : kind_ == Kind::pistol ? 6 : kind_ == Kind::large_sword ? 48 : 16;
    begin_as_shot();
    if (kind_ != Kind::large_sword) me().sprite.palette = maker()->sprite.palette;  // his colours
    if (!give_picture(tiles, look())) return false;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    me().flags.goes_through = me().flags.falls = me().flags.repeats = true;
    me().flags.passes_things = kind_ != Kind::large_sword;
    me().set_speed(me().ahead(-0x2a0), -0x440);
    if (kind_ == Kind::large_sword) {
        me().place.x += me().ahead(0x2000);
        me().place.y -= 0x2000;
    }
    return true;
}

void DroppedWeapon::behave() {
    constexpr int stays = 12;
    me().speed.x = static_cast<std::int16_t>(slowed(me().speed.x, 8));
    if (me().sprite.variant != look().variant) {
        if (++me().timer > stays) me().flags.hidden = (me().timer & 2) == 0;
        return;
    }
    if (me().speed.y <= 0 || !me().contact.ground) return;
    me().speed.y = -0x280;
    me().flags.falls = true;
    ++me().sprite.variant;
    if (kind_ == Kind::gun && chance(2) != 0) me().sprite.flags.upside_down = true;
}

}  // namespace game
