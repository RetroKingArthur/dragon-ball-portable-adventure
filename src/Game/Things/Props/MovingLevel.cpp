#include "Game/Things/Props/MovingLevel.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {
namespace {

void only_to_be_there(ThingState& it) {
    it.flags.stays_when_far = it.flags.hidden = it.flags.is_still = it.flags.goes_through = it.flags.no_hits = it.flags.never_falls = true;
}

Area as_wide_as_screen(Area area) {
    area.right = area.left + Camera::screen_width;
    return area;
}

constexpr int part = 0x400;  // of an endless level that is the same again, in pixels

}  // namespace

bool MovingLimits::enter() {
    constexpr std::uint32_t is_endless = 0x100;
    Limits& camera = around_.whole_level().camera_limits();
    Limits& movement = around_.whole_level().movement_limits();
    around_.level_speed() = 1;
    set_up();
    const int bottom = camera.goal().bottom;
    camera.add_now(as_wide_as_screen(camera.goal()));
    Area all = as_wide_as_screen(movement.goal());
    all.bottom = bottom;
    movement.add_now(all);
    cameras_ = camera.count();
    movements_ = movement.count();
    start((place().flags & is_endless) != 0 ? &MovingLimits::go_on : &MovingLimits::go_on_until_the_end, 0);
    only_to_be_there(it());
    return true;
}

void MovingLimits::go_on_until_the_end() {
    if (around_.width() > around_.whole_level().camera_limits().goal().right) go_on();
}

void MovingLimits::go_on() {
    Level& level = around_.whole_level();
    if (cameras_ != level.camera_limits().count() || movements_ != level.movement_limits().count()) return;
    const int speed = around_.level_speed();
    for (Limits* const limits : {&level.camera_limits(), &level.movement_limits()}) {
        Area area = limits->goal();
        area.left += speed;
        area.right += speed;
        limits->set_goal(area);
    }
    player().moved_by.x = static_cast<std::int16_t>(speed * parts_of_pixel);
}

bool EndlessLevel::enter() {
    set_up();
    around_.whole_level().set_switches(Level::switches_of(Layer::middle, Level::not_drawn | Level::own_scroll | Level::not_moved));
    start(&EndlessLevel::watch, 0);
    only_to_be_there(it());
    return true;
}

void EndlessLevel::watch() {
    constexpr int outside = 255;
    if (!has_begun_to_move_) around_.placed_things().go_on();
    const Area area = around_.whole_level().camera_limits().goal();
    const int at = player().place.x >> 8;
    const bool is_inside = area.left <= at && at <= area.right + outside;
    if (!is_inside && !around_.level().flags.stands_still) player().place.x &= part * parts_of_pixel - 1;
    if (around_.level_speed() > 1) has_begun_to_move_ = true;
    around_.level().place_mask = -1;
    if (around_.width() <= area.right + outside && (player().place.x >> 8 & (part - 1)) > outside) go_back();
}

void EndlessLevel::go_back() {
    Limits& camera = around_.whole_level().camera_limits();
    Limits& movement = around_.whole_level().movement_limits();
    Area area = camera.goal();
    area.left &= part - 1;
    area = as_wide_as_screen(area);
    for (Limits* const limits : {&camera, &movement}) {
        limits->remove_now();
        limits->add_now(area);
    }
    around_.level().place_mask = part * parts_of_pixel - 1;
    around_.placed_things().stop();
}

}  // namespace game
