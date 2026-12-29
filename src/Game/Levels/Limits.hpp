#pragma once
// A rectangle that nobody leaves: one of them holds the camera, another one everybody who moves. New ones are laid on top of the old ones, and the edges
// move towards the one on top until they are there.
#include <vector>

namespace game {

struct Area {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    bool operator==(const Area&) const = default;
};

class Limits {
public:
    static constexpr int usual_speed = 4;  // pixels in a step
    // What happens to the speed when new ones come
    enum class NewOnes : bool { keep_speed, reset_speed };
    explicit Limits(NewOnes how) : how_(how) {}

    // The first one, and it holds at once
    void begin(const Area& area);
    void add(const Area& area);
    void add_now(const Area& area);
    // The one on top. The last one stays until another one comes.
    void remove();
    void remove_now();
    void clear() { *this = Limits(how_); }
    void set_speed(int x, int y);
    int speed_x() const { return speed_x_; }
    int speed_y() const { return speed_y_; }

    // Where the edges are now, and where they will be
    const Area& now() const { return now_; }
    void set_now(const Area& area) { now_ = area; }
    const Area& goal() const { return pile_.back(); }
    void set_goal(const Area& area) { pile_.back() = area; }
    int count() const { return static_cast<int>(pile_.size()); }
    const Area& area(int number) const { return pile_.at(static_cast<std::size_t>(number)); }  // 0: the lowest

    void step();
    bool changing() const { return changing_; }

private:
    void jump(const Area& area);

    NewOnes how_;
    std::vector<Area> pile_;
    Area now_;
    int speed_x_ = usual_speed;
    int speed_y_ = usual_speed;
    bool changing_ = false;
    bool was_changed_ = false;
};

}  // namespace game
