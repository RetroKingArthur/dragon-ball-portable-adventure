#include "Game/Levels/PlacedThings.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int block = 32;  // pixels
constexpr int list_of_level = 1;
constexpr int list_of_finds = 3;

int keep_between(int value, int lowest, int highest) {
    if (value < lowest) return lowest;
    return value > highest ? highest : value;
}

bool is_inside(int value, int first, int last) { return first <= value && value <= last; }

}  // namespace

int PlacedThings::columns() const { return window_.width / block; }
int PlacedThings::rows() const { return window_.height / block; }

void PlacedThings::put_window(Point around) {
    corner_.x = keep_between(around.x + window_.x, 0, level_.width() - window_.width);
    corner_.y = keep_between(around.y + window_.y, 0, level_.height() - window_.height);
    column_ = corner_.x / block;
    row_ = corner_.y / block;
}

void PlacedThings::start(Point around, Window window) {
    closed_ = false;
    maker_.forget_beaten();
    window_ = window;
    put_window(around);
}

void PlacedThings::go_on_at(Point around) {
    if (!stopped_) return;
    put_window(around);
    stopped_ = false;
}

void PlacedThings::make(const ThingPlace& place) {
    std::vector<Made>& list = made_[static_cast<std::size_t>(place.list)];
    const int level = level_.map().number();
    if (std::ranges::any_of(list, [&](const Made& made) { return made.id == place.id && made.level == level; })) return;
    if (place.list == list_of_finds && place.find && maker_.was_found(*place.find)) return;
    list.push_back({++serial_, level, place.id, static_cast<int>(&place - level_.map().things().data())});
    if (!maker_.make(place)) forget(place.list, place.id);
}

void PlacedThings::make_always_there() {
    if (stopped_ || closed_) return;
    for (const ThingPlace& place : level_.map().things())
        if ((place.flags & ThingPlace::always_there) != 0) make(place);
}

void PlacedThings::make_in_window() {
    if (stopped_ || closed_) return;
    const int left = column_;
    const int top = row_;
    const int right = left + columns();
    const int bottom = top + rows();
    for (const ThingPlace& place : level_.map().things()) {
        const bool in_columns = is_inside(place.x / block, left, right);
        const bool in_rows = is_inside(place.y / block, top, bottom);
        const bool near = (place.flags & ThingPlace::any_column) != 0 ? in_rows : (place.flags & ThingPlace::any_row) != 0 && in_columns;
        if ((in_columns && in_rows) || near) make(place);
    }
}

void PlacedThings::make_column(int column) {
    if (stopped_ || closed_) return;
    const int top = row_;
    const int bottom = top + rows();
    for (const ThingPlace& place : level_.map().things())
        if (place.x / block == column && (is_inside(place.y / block, top, bottom) || (place.flags & ThingPlace::any_row) != 0)) make(place);
}

void PlacedThings::make_row(int row) {
    if (stopped_ || closed_) return;
    const int left = column_;
    const int right = left + columns();
    for (const ThingPlace& place : level_.map().things())
        if (place.y / block == row && (is_inside(place.x / block, left, right) || (place.flags & ThingPlace::any_column) != 0)) make(place);
}

// To the left and upwards the original makes only what stands in the first column or row of before, even when the window has moved by more: its loop counts in
// the wrong direction
void PlacedThings::follow_camera() {
    const Camera& camera = level_.camera();
    const Area& limits = level_.movement_limits().now();
    const Point before = corner_;

    corner_.x = keep_between(camera.x() + camera.centre().x + window_.x, 0, limits.right);
    if (const int next = corner_.x / block; corner_.x >= before.x) {
        const int first = column_;
        for (int i = 0; i < next - first; ++i) make_column(first + columns() + i);
        column_ = next;
    } else if (next != column_) {
        make_column(column_);
        column_ = next;
    }

    corner_.y = keep_between(camera.y() + camera.centre().y + window_.y, 0, limits.bottom);
    if (const int next = corner_.y / block; corner_.y >= before.y) {
        const int first = row_;
        for (int i = 0; i < next - first; ++i) make_row(first + rows() + i);
        row_ = next;
    } else if (next != row_) {
        make_row(row_);
        row_ = next;
    }
}

void PlacedThings::forget(int list, int id) {
    const int level = level_.map().number();
    std::erase_if(made_[static_cast<std::size_t>(list)], [&](const Made& made) { return made.id == id && made.level == level; });
}

void PlacedThings::forget_all() {
    for (int list = 0; list < list_of_finds; ++list) made_[static_cast<std::size_t>(list)].clear();
}

void PlacedThings::close() {
    made_[list_of_level].clear();
    made_[list_of_finds].clear();
    closed_ = true;
}

void PlacedThings::reset() {
    for (auto& list : made_) list.clear();
    stopped_ = closed_ = false;
}

}  // namespace game
