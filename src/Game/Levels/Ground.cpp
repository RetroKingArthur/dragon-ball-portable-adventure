#include "Game/Levels/Ground.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

enum class Hold : std::uint8_t {
    nothing = 0x00,
    floor = 0x10,    // from above only
    ceiling = 0x20,  // from below only
    step = 0x30,     // a floor, but not for those who stand only on slopes
    wall = 0x40,
};

Hold hold_of(GroundPoint point) { return static_cast<Hold>(point.kind & 0xf0); }

constexpr GroundPoint wall{static_cast<int>(Hold::wall), true};
constexpr int deepest = 9;  // pixels: it is not moved further out in one step

Span wide(const Area& area) { return {area.left, static_cast<std::uint16_t>(area.right - area.left)}; }
Span high(const Area& area) { return {area.top, static_cast<std::uint16_t>(area.bottom - area.top)}; }

// The first distance at which nothing holds any more
template <class Holds>
int way_out(Holds holds) {
    int distance = 1;
    while (distance < deepest && holds(distance)) ++distance;
    return distance;
}

}  // namespace

GroundPoint Ground::on_map(int x, int y) const {
    // The original looks beside the point
    constexpr int right = 4;
    constexpr int below = 8;
    return map_.ground_at(x + right, y + below);
}

GroundPoint Ground::at(int x, int y) const {
    const auto has = [&](const Area& area) { return area.left <= x && x <= area.right && area.top <= y && y <= area.bottom; };
    if (!has(limits_) || std::ranges::any_of(near_, has)) return wall;
    return on_map(x, y);
}

bool Ground::is_something(int x, int y) const {
    const GroundPoint point = at(x, y);
    return point.solid || point.kind != 0;
}

void Ground::look_around(const Body& body, std::span<const Area> things) {
    constexpr int margin = 4;
    near_.clear();
    const Area now = body.area();
    const Area way{now.left - margin, now.top - margin, (body.before.x >> 8) + body.box.right + margin, (body.before.y >> 8) + body.box.bottom + margin};
    for (const Area& thing : things)
        if (wide(way).touches(wide(thing)) && high(way).touches(high(thing))) near_.push_back(thing);
}

// One body in one step
class Ground::Collision {
public:
    Collision(const Ground& ground, Body& body) : ground_(ground), body_(body) {
        const int width = body.box.right - body.box.left;
        const int height = body.box.bottom - body.box.top;
        x_ = body.x() + body.box.left + (width >> 1);
        y_ = body.y() + body.box.top + (height >> 1);
        before_y_ = (body.before.y >> 8) + body.box.top + (height >> 1);
        left_ = -(width >> 1);
        right_ = width + left_;
        top_ = -(height >> 1);
        bottom_ = height + top_;
    }

    void run(bool stood);

private:
    // How far above the feet the sides are tested
    static constexpr int corner = 6;

    Hold was(int x, int y) const { return x < 0 || y < 0 ? Hold::wall : hold_of(ground_.on_map(x, y)); }
    // A floor holds who comes from above and was not in it before
    bool floor_holds(int x, int y, int y_before) const {
        const Hold hold = hold_of(ground_.at(x, y));
        if (hold == Hold::nothing || hold == Hold::wall) return hold == Hold::wall;
        if (body_.place.y < body_.before.y) return false;
        return (hold == Hold::floor || (hold == Hold::step && !body_.only_on_slopes)) && was(x, y_before) != hold;
    }
    bool ceiling_holds(int x, int y, int y_before) const {
        const Hold hold = hold_of(ground_.at(x, y));
        if (hold == Hold::nothing || hold == Hold::wall) return hold == Hold::wall;
        return body_.place.y < body_.before.y && hold == Hold::ceiling && was(x, y_before) != hold;
    }
    bool wall_holds(int x, int y) const { return hold_of(ground_.at(x, y)) == Hold::wall; }

    void touch_wall(bool on_the_left) { (on_the_left == body_.looks_left ? body_.contact.wall_ahead : body_.contact.wall_behind) = true; }

    void stop_at_floor();
    void stop_at_ceiling();
    void stop_upper_corner(int side);
    void stop_lower_corner(int side);
    // `outwards`: -1 for the left side
    void stop_at_side(int side, int outwards, int above_feet);
    void follow_slope(int x_before);
    int slope_at(int side);

    const Ground& ground_;
    Body& body_;
    int x_ = 0;  // the middle of the body
    int y_ = 0;
    int before_y_ = 0;
    int left_ = 0;  // from there
    int right_ = 0;
    int top_ = 0;
    int bottom_ = 0;
};

void Ground::Collision::stop_at_floor() {
    const int feet = before_y_ + bottom_;
    if (!floor_holds(x_, y_ + bottom_ + 1, feet + 1)) return;
    body_.contact.ground = true;
    if (floor_holds(x_, y_ + bottom_, feet)) y_ -= way_out([&](int i) { return floor_holds(x_, y_ + bottom_ - i, feet - i); });
}

void Ground::Collision::stop_at_ceiling() {
    const int head = before_y_ + top_;
    if (!ceiling_holds(x_, y_ + top_ - 1, head - 1)) return;
    body_.contact.ceiling = true;
    if (ceiling_holds(x_, y_ + top_, head)) y_ += way_out([&](int i) { return ceiling_holds(x_, y_ + top_ + i, head - i); });
}

void Ground::Collision::stop_upper_corner(int side) {
    const int x = x_ + side;
    const int head = before_y_ + top_;
    if (ground_.is_something(x, y_ + top_ + corner)) return;
    body_.contact.ceiling = true;
    if (ceiling_holds(x, y_ + top_, head)) y_ += way_out([&](int i) { return ceiling_holds(x, y_ + top_ + i, head - i); });
}

void Ground::Collision::stop_lower_corner(int side) {
    const int x = x_ + side;
    const int before = before_y_ + bottom_ - corner;
    if (!floor_holds(x, y_ + bottom_ + 1, before + 1) || wall_holds(x, y_ + bottom_ - corner)) return;
    body_.contact.ground = true;
    if (floor_holds(x, y_ + bottom_, before)) y_ -= way_out([&](int i) { return floor_holds(x, y_ + bottom_ - i, before - i); });
}

void Ground::Collision::stop_at_side(int side, int outwards, int above_feet) {
    const int x = x_ + side;
    int y = y_ + bottom_ - above_feet;
    if (!wall_holds(x + outwards, y)) {
        if (!wall_holds(x + outwards, y_ + top_ + 1)) return;
        y = y_ + top_;
    }
    touch_wall(outwards < 0);
    if (wall_holds(x, y)) x_ -= outwards * way_out([&](int i) { return wall_holds(x - outwards * i, y); });
}

// How far below this foot the ground is. 0: there is none, or it need not move for it.
int Ground::Collision::slope_at(int side) {
    const int x = x_ + side;
    const int y = y_ + bottom_ + corner;
    const int before = before_y_ + bottom_;
    if (!floor_holds(x, y + 1, before + 1)) return 0;
    body_.contact.ground = true;
    if (!floor_holds(x, y, before)) return 0;
    return way_out([&](int i) { return floor_holds(x, y - i, before - i); }) - corner;
}

// Downhill it stays on the ground
void Ground::Collision::follow_slope(int x_before) {
    const int right = body_.place.x < body_.before.x || x_before >= x_ ? slope_at(right_) : 0;
    const int left = body_.place.x > body_.before.x || x_before <= x_ ? slope_at(left_) : 0;
    y_ -= right != 0 && left != 0 ? std::max(right, left) : right + left;
}

void Ground::Collision::run(bool stood) {
    const int x = x_;
    const int y = y_;
    stop_at_floor();
    stop_at_ceiling();
    if (ceiling_holds(x_ + right_, y_ + top_ - 1, before_y_ + top_ - 1))
        stop_upper_corner(right_);
    else if (ceiling_holds(x_ + left_, y_ + top_ - 1, before_y_ + top_ - 1))
        stop_upper_corner(left_);
    if (body_.before.y <= body_.place.y) {
        stop_lower_corner(left_);
        stop_lower_corner(right_);
    }
    const int above_feet = stood ? 8 : 2;
    stop_at_side(left_, -1, above_feet);
    stop_at_side(right_, 1, above_feet);
    if (!body_.contact.ground && !body_.falls && !body_.never_falls) follow_slope(x);
    body_.place.x += (x_ - x) * parts_of_pixel;
    body_.place.y += (y_ - y) * parts_of_pixel;
}

void Ground::stop(Body& body) {
    if (body.goes_through && body.is_still) return;
    const bool stood = body.contact.ground || body.contact.inside;
    body.contact = {};
    limits_ = body.limits;
    if (body.goes_through || (body.is_still && !body.is_player)) {
        const auto middle = [&](Body::Pair place) {
            return at((place.x >> 8) + body.box.left + ((body.box.right - body.box.left) >> 1), (place.y >> 8) + body.box.top + ((body.box.bottom - body.box.top) >> 1));
        };
        const auto nothing = [](GroundPoint point) { return !point.solid && point.kind == 0; };
        const GroundPoint now = middle(body.place);
        if (hold_of(now) != Hold::wall && (nothing(now) || body.before.y >= body.place.y || !nothing(middle(body.before)))) return;
        body.contact = {true, true, true, true, true};
        return;
    }

    Collision(*this, body).run(stood);

    if (body.only_on_slopes) {
        const Area feet = body.area();
        if (!is_something(feet.left, feet.bottom + 1) && !is_something(feet.right, feet.bottom + 1)) body.only_on_slopes = false;
    }
    if (body.contact.ground)
        body.falls = false;
    else if (!body.never_falls)
        body.falls = true;
}

bool Ground::touches_anything(const Body& body) {
    limits_ = body.limits;
    const Area area = body.area();
    return is_something(area.left, area.top) || is_something(area.left, area.bottom) || is_something(area.right, area.top) || is_something(area.right, area.bottom);
}

int Ground::ground_below(const Body& body) const {
    constexpr int deep = 12;
    const Area area = body.area();
    const int y = area.bottom + deep;
    return (is_something(body.x(), y) ? middle : 0) | (is_something(area.left, y) ? left : 0) | (is_something(area.right, y) ? right : 0);
}

bool Ground::wall_ahead(const Body& body, int distance, int down) const {
    return is_something(body.looks_left ? body.area().left - distance : body.area().right + distance, body.y() + down);
}

int Ground::slope_below(const Body& body) {
    look_past_things();
    const Area area = body.area();
    const int y = area.bottom + 1;
    const bool left_stands = is_something(area.left, y);
    if (left_stands == is_something(area.right, y)) return 0;
    const int x = left_stands ? area.right : area.left;
    const int width = std::abs(area.right - area.left);
    int depth = 0;
    for (const int deeper : {width >> 2, width >> 1, width}) {
        ++depth;
        if (is_something(x, y + deeper)) return left_stands ? 7 - depth : depth;
    }
    return 0;
}

}  // namespace game
