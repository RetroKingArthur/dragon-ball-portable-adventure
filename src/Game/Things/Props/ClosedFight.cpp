#include "Game/Things/Props/ClosedFight.hpp"

#include "Game/Things/PlayerState.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int third_group = 2;

// An edge jumps to 96 pixels before its goal, or before the edge of the screen if that comes first. When it is nearer already it stays.
int jumped(int from, int goal, int screen) {
    constexpr int left_to_go = 96;
    const auto before = [&](int end) {
        if (end - from > left_to_go) return end - left_to_go;
        return from - end > left_to_go ? end + left_to_go : from;
    };
    if (from < goal) {
        if (goal < screen) return before(goal);
        if (from < screen && screen < goal) return before(screen);
    } else if (from > goal) {
        if (goal > screen) return before(goal);
        if (from > screen && screen > goal) return before(screen);
    }
    return from;
}

}  // namespace

bool ClosedFight::enter() {
    set_up();
    around_.forget_beaten(third_group);
    can_close_ = !has(after_first_group) && !has(after_second_group);
    start(&ClosedFight::watch, 0);
    it().flags.stays_when_far = it().flags.hidden = it().flags.is_still = it().flags.goes_through = it().flags.no_hits = it().flags.never_falls = true;
    return true;
}

void ClosedFight::leave() {
    around_.level().flags.is_closed = false;
    PlacedThing::leave();
}

Area ClosedFight::edges() const {
    const auto& bytes = place().extra;
    const auto pixels = [&](std::size_t first) { return bytes[first] | bytes[first + 1] << 8; };
    return {pixels(2), pixels(0), pixels(6), pixels(4)};
}

Area ClosedFight::screen() {
    const Body::Pair corner = around_.camera();
    return {corner.x, corner.y, corner.x + Camera::screen_width, corner.y + Camera::screen_height};
}

void ClosedFight::watch() {
    if (can_close_) {
        if (is_ready_to_close()) close();
        return;
    }
    const auto beaten = around_.beaten();
    can_close_ = (!has(after_first_group) || beaten[0] != 0) && (!has(after_second_group) || beaten[1] != 0);
}

bool ClosedFight::is_ready_to_close() {
    const auto& [x, y, width, height] = place().area;
    const bool is_inside = has(around_the_screen) ? opponent().body().is_in_front_of(it().body(), x, y, width, height)
                                                  : opponent().shows_in((it().place.x >> 8) + x, (it().place.y >> 8) + y, width, height);
    return is_inside && (!around_.shows_nothing() || has(closes_in_scene));
}

ClosedFight::Both ClosedFight::goals() {
    constexpr int below_camera = 144;
    constexpr int below_all = 16;
    const Area all = edges();
    if (!has(down_to_ground)) return {all, all};
    const int height = around_.height();
    const auto down_to = [&](int bottom) { return Area{all.left, all.top, all.right, bottom}; };
    if (!has(same_ground_for_all) || (has(around_the_screen) && !has(closes_at_once))) return {down_to(height - below_camera), down_to(height - below_all)};
    return {has(closes_at_once) ? all : down_to(height - below_camera), down_to(height - below_camera)};
}

Area ClosedFight::begins_from(const Area& now) {
    constexpr int border = 16;
    const Area goal = edges();
    const Area seen = screen();
    const auto inside = [](int value, int size) { return value < border ? border : std::min(value, size - border); };
    return {inside(jumped(now.left, goal.left, seen.left), around_.width()), inside(jumped(now.top, goal.top, seen.top), around_.height()),
            inside(jumped(now.right, goal.right, seen.right), around_.width()), inside(jumped(now.bottom, goal.bottom, seen.bottom), around_.height())};
}

void ClosedFight::close() {
    if (!has(gives_no_alert)) around_.show_sign(StatusSign::alert);
    Level& level = around_.whole_level();
    Limits& camera = level.camera_limits();
    Limits& movement = level.movement_limits();
    auto [for_camera, for_movement] = goals();
    if (has(closes_at_once)) {
        camera.add_now(for_camera);
        movement.add_now(for_movement);
    } else if (has(around_the_screen)) {
        const auto beside_screen = [&](const Area& beside) {
            const auto small = [](int value) { return static_cast<std::int16_t>(value); };
            return level.around_screen({small(beside.left), small(beside.top), small(beside.right), has(down_to_ground) ? beside.bottom : small(beside.bottom)});
        };
        camera.add_now(beside_screen(for_camera));
        movement.add_now(beside_screen(for_movement));
    } else {
        camera.add(for_camera);
        movement.add(for_movement);
        if (!has(edges_do_not_jump)) {
            Area camera_now = begins_from(camera.now());
            Area movement_now = begins_from(movement.now());
            if (has(down_to_ground)) {
                camera_now.bottom = around_.height() - 144;
                movement_now.bottom = around_.height() - 16;
            }
            camera.set_now(camera_now);
            movement.set_now(movement_now);
        }
    }
    if (has(holds_the_screen)) {
        const int speed = around_.level_speed();
        for (Limits* const limits : {&camera, &movement}) {
            limits->set_now(screen());
            limits->set_speed(speed, speed);
        }
    }
    start(&ClosedFight::wait_or_open, std::nullopt);
}

void ClosedFight::wait_or_open() {
    Level& level = around_.whole_level();
    if (!level.movement_limits().changing() && !level.camera_limits().changing()) around_.level().flags.is_closed = true;
    if (!is_won()) return;
    open();
    it().health = 0;
    it().flags.gone = true;
}

bool ClosedFight::is_won() {
    constexpr int second = 60;
    if (!has(for_some_time)) return static_cast<std::int16_t>(around_.beaten()[third_group]) >= place().level;
    if (seconds_ >= place().level) return true;
    if (steps_ > second) {
        steps_ = 0;
        ++seconds_;
    }
    ++steps_;
    return false;
}

void ClosedFight::open() {
    Level& level = around_.whole_level();
    if (!has(never_opens))
        for (Limits* const limits : {&level.camera_limits(), &level.movement_limits()}) {
            if (has(opens_at_once))
                limits->remove_now();
            else
                limits->remove();
            if (!has(holds_the_screen)) continue;
            const auto as_wide_as_screen = [&](Area area) {
                area.left = screen().left;
                area.right = screen().right;
                return area;
            };
            limits->set_goal(as_wide_as_screen(limits->goal()));
            limits->set_now(as_wide_as_screen(limits->now()));
        }
    if (!has(shows_no_way)) around_.show_sign(has(then_to_the_left) ? StatusSign::go_left : StatusSign::go_right);
    if (!has(keeps_count)) around_.forget_beaten(third_group);
    around_.level().flags.is_closed = false;
}

}  // namespace game
