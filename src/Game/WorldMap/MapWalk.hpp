#pragma once
// The figure's way from one place of the map to another, along the points of a path.
#include "Game/WorldMap/MapData.hpp"

namespace game {

class MapWalk {
public:
    void stand_at(MapPoint place);
    // `steps`: until the first point
    void start(const MapPath& path, bool forward, MapPoint goal, int steps);
    // One step. True when the figure is there.
    bool step();
    MapPoint at() const { return {position_.x / parts, position_.y / parts}; }

private:
    static constexpr int parts = 64;  // of a pixel

    bool is_on_path(int point) const { return point >= 0 && point < static_cast<int>(path_->points.size()); }
    void go_to(MapPoint point, int steps);

    const MapPath* path_ = nullptr;
    MapPoint goal_;
    MapPoint position_;
    MapPoint speed_;
    int direction_ = 1;
    int point_ = 0;
    int steps_left_ = 0;
};

}  // namespace game
