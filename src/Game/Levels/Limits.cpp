#include "Game/Levels/Limits.hpp"

#include <algorithm>

namespace game {
namespace {

// Towards a smaller number the last step can go too far, and the next one corrects it. That is a mistake of the original.
void approach(int& edge, int goal, int speed) {
    if (goal < edge)
        edge -= speed;
    else if (goal - edge > speed)
        edge += speed;
    else
        edge = goal;
}

}  // namespace

void Limits::begin(const Area& area) {
    pile_.assign(1, area);
    now_ = area;
}

void Limits::add(const Area& area) {
    pile_.push_back(area);
    if (how_ == NewOnes::reset_speed) set_speed(usual_speed, usual_speed);
}

void Limits::add_now(const Area& area) {
    add(area);
    jump(area);
}

void Limits::remove() {
    set_speed(usual_speed, usual_speed);
    if (pile_.size() > 1) pile_.pop_back();
}

void Limits::remove_now() {
    remove();
    jump(goal());
}

void Limits::set_speed(int x, int y) {
    speed_x_ = x;
    speed_y_ = y;
}

void Limits::jump(const Area& area) {
    now_ = area;
    was_changed_ = true;
}

void Limits::step() {
    const Area& goal = pile_.back();
    if (goal == now_) {
        changing_ = was_changed_;
        was_changed_ = false;
        return;
    }
    changing_ = was_changed_ = true;
    approach(now_.left, goal.left, speed_x_);
    approach(now_.right, goal.right, speed_x_);
    approach(now_.top, goal.top, speed_y_);
    approach(now_.bottom, goal.bottom, speed_y_);
}

}  // namespace game
