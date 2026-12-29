#include "Game/Things/Body.hpp"

#include <utility>

namespace game {

void Body::keep_in_limits() {
    constexpr int margin = 4;
    if (limits.left + margin > area().left) place.x = (limits.left + margin - box.left) * parts_of_pixel;
    if (limits.right - margin < area().right) place.x = (limits.right - margin - box.right) * parts_of_pixel;
    if (limits.top + margin > area().top) place.y = (limits.top + margin - box.top) * parts_of_pixel;
    if (limits.bottom - margin < area().bottom) place.y = (limits.bottom - margin - box.bottom) * parts_of_pixel;
}

bool Body::is_at(int left, int top, int width, int height) const {
    return Span{x(), 1}.touches({left, static_cast<std::uint16_t>(width)}) && Span{y(), 1}.touches({top, static_cast<std::uint16_t>(height)});
}

bool Body::is_in_front_of(const Body& other, int ahead, int down, int width, int height) const {
    const int wide = static_cast<std::uint16_t>(width);
    return is_at(other.looks_left ? other.x() - ahead - wide : other.x() + ahead, other.y() + down, wide, height);
}

Area sorted_box(int x1, int y1, int x2, int y2) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    return {x1, y1, x2, y2};
}

}  // namespace game
