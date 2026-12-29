#pragma once
// Which part of the level is seen. It follows a point, inside of its limits.
#include "Game/Levels/Limits.hpp"

namespace game {

struct Point {
    int x = 0;
    int y = 0;
};

class Camera {
public:
    static constexpr int screen_width = 240;
    static constexpr int screen_height = 160;

    // `centre`: where on the screen the point is that it follows. `size`: of the level, in pixels
    void start(Point follows, Point centre, Point size);
    void follow(Point point, const Area& limits);
    void clear() { *this = {}; }

    // The upper left corner of what is seen
    int x() const { return place_.x; }
    int y() const { return place_.y; }
    Point centre() const { return centre_; }
    // It looks this far beside its point: for shaking, and in talks
    Point& shift() { return shift_; }
    // It goes back by an eighth, at least a pixel
    void wear_off_shift();

private:
    Point place_;
    Point centre_;
    Point shift_;
};

}  // namespace game
