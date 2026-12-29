#include "Game/Levels/Camera.hpp"

namespace game {
namespace {

// Unlike std::clamp this has an answer when there is less room than the screen needs: the lowest place
int keep_between(int value, int lowest, int highest) {
    if (value < lowest) return lowest;
    return value > highest ? highest : value;
}

}  // namespace

void Camera::start(Point follows, Point centre, Point size) {
    centre_ = centre;
    place_.x = keep_between(follows.x - centre.x + shift_.x, 0, size.x - screen_width);
    place_.y = keep_between(follows.y - centre.y + shift_.y, 0, size.y - screen_height);
}

void Camera::follow(Point point, const Area& limits) {
    place_.x = keep_between(point.x - centre_.x + shift_.x, limits.left, limits.right - screen_width);
    place_.y = keep_between(point.y - centre_.y + shift_.y, limits.top, limits.bottom - screen_height);
}

void Camera::wear_off_shift() {
    for (int* const way : {&shift_.x, &shift_.y})
        if (*way != 0) *way -= *way >> 3 != 0 ? *way >> 3 : 1;
}

}  // namespace game
