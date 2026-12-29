#include "Game/WorldMap/MapWalk.hpp"

namespace game {

void MapWalk::stand_at(MapPoint place) { position_ = {place.x * parts, place.y * parts}; }

void MapWalk::go_to(MapPoint point, int steps) {
    steps_left_ = steps;
    speed_ = {(point.x * parts - position_.x) / steps, (point.y * parts - position_.y) / steps};
}

void MapWalk::start(const MapPath& path, bool forward, MapPoint goal, int steps) {
    path_ = &path;
    goal_ = goal;
    direction_ = forward ? 1 : -1;
    point_ = forward ? -1 : static_cast<int>(path.points.size());
    go_to(path.points[static_cast<std::size_t>(point_ + direction_)], steps);
}

bool MapWalk::step() {
    constexpr int steps_between_points = 4;
    if (--steps_left_ > 0) {
        position_.x += speed_.x;
        position_.y += speed_.y;
        return false;
    }
    point_ += direction_;
    if (!is_on_path(point_)) return true;
    stand_at(path_->points[static_cast<std::size_t>(point_)]);
    if (is_on_path(point_ + direction_))
        go_to(path_->points[static_cast<std::size_t>(point_ + direction_)], steps_between_points);
    else
        go_to(goal_, 2 * steps_between_points);
    return false;
}

}  // namespace game
