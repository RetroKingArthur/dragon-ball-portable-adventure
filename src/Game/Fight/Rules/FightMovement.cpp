#include "Game/Fight/Rules/FightBoxes.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int pixel = 256;
constexpr int floor_y = 488 * pixel;
constexpr int stage_width = 512;
constexpr int view_width = 240;

}  // namespace

bool FightMovement::step(const Input&) {
    if (stands_still_) {
        --moment_.pause;
    } else {
        const bool pushed = push_apart();
        for (Fighter& fighter : two_)
            if (!fighter.moves_by_itself) {
                move(fighter, pushed);
                fighter.sprite.x = static_cast<std::int16_t>(fighter.screen_x);
                fighter.sprite.y = static_cast<std::int16_t>(fighter.screen_y);
            }
    }
    boxes_.clear();
    return true;
}

// True if they were pushed in the air: then neither goes on against the other
bool FightMovement::push_apart() {
    if (two_[0].has_no_body || two_[1].has_no_body) return false;
    const auto shape = [this](const Fighter& fighter) -> const FighterShape& { return data_.fighter(fighter.character).shape; };
    const bool first_is_above = two_[0].y < two_[1].y;
    const Fighter& above = two_[first_is_above ? 0 : 1];
    const Fighter& below = two_[first_is_above ? 1 : 0];
    if (above.y + above.boxes[0].top * pixel < below.y + (below.boxes[0].top + shape(below).top) * pixel) return false;

    const bool first_is_left = two_[0].x < two_[1].x;
    Fighter& left = two_[first_is_left ? 0 : 1];
    Fighter& right = two_[first_is_left ? 1 : 0];
    const int overlap = left.x + (left.boxes[0].left + shape(left).right) * pixel - (right.x + (-right.boxes[0].left + shape(right).left) * pixel);
    if (overlap <= 0) return false;
    const bool in_air = left.in_air || right.in_air;
    const int way = in_air ? pixel : overlap >> 1;
    left.x -= way;
    right.x += way;
    return in_air;
}

void FightMovement::move(Fighter& fighter, bool keeps_away) {
    const FighterShape& in_air = data_.fighter(fighter.character).shape_in_air;
    fighter.touched = 0;
    if (!keeps_away || fighter.speed_x <= 0) {
        const int speed = (fighter.orders & order::charge) != 0 ? fighter.speed_x >> 1 : fighter.speed_x;
        fighter.x += (speed * fighter.direction()) >> moment_.slowness;
    }
    const Speeds& limits = *fighter.speeds;
    const auto change = [](int speed, int by, int most, int least) {
        speed = static_cast<std::int16_t>(speed + by);
        return speed > most ? most : std::max(speed, least);
    };
    fighter.speed_x = change(fighter.speed_x, fighter.change_x, limits.most_x, limits.least_x);
    fighter.y = std::max(fighter.y + (fighter.speed_y >> moment_.slowness), in_air.bottom * pixel);
    fighter.speed_y = change(fighter.speed_y, fighter.change_y, limits.most_y, limits.least_y);
    const int lowest = fighter.in_air ? fighter.y + in_air.bottom * pixel : fighter.y;
    if (fighter.speed_y != 0 && lowest >= floor_y) {
        fighter.touched |= touch::floor;
        fighter.speed_y = fighter.change_y = 0;
    }
    keep_in_stage(fighter);
    fighter.screen_x = (fighter.x >> 8) - camera_->place().x;
    fighter.screen_y = (fighter.y >> 8) - camera_->place().y;
    if (fighter.weight != FighterSight::not_there) keep_in_view(fighter);
    if (fighter.state != act::hover) return;
    // Neither far above nor far below the picture
    constexpr int tolerance = 5;
    constexpr int height = 160;
    const int top = fighter.screen_y + in_air.top;
    if (top < -tolerance)
        fighter.y += tolerance * pixel;
    else if (top < 0)
        fighter.y = (camera_->place().y - in_air.top) * pixel;
    if (fighter.screen_y + in_air.bottom - height > tolerance) fighter.y -= tolerance * pixel;
}

void FightMovement::keep_in_stage(Fighter& fighter) {
    const int half = data_.fighter(fighter.character).shape.right;
    const int shift = fighter.boxes[0].left * fighter.direction();
    const int place = fighter.x + shift * pixel;
    if (place >= half * pixel && place <= (stage_width - half) * pixel) return;
    fighter.touched |= touch::wall;
    fighter.x = ((place < half * pixel ? half : stage_width - half) - shift) * pixel;
    fighter.speed_x = 0;
}

void FightMovement::keep_in_view(Fighter& fighter) {
    constexpr int near = 8;
    const int half = data_.fighter(fighter.character).shape.right;
    const bool is_left = fighter.screen_x < half + near;
    if (!is_left && fighter.screen_x <= view_width - near - half) return;
    fighter.touched |= touch::near_edge_of_view;
    const bool is_outside = is_left ? fighter.screen_x < half : fighter.screen_x > view_width - half;
    if (!is_outside) return;
    fighter.touched |= touch::edge_of_view;
    fighter.x = (camera_->place().x + (is_left ? half : view_width - half)) * pixel;
}

}  // namespace game
