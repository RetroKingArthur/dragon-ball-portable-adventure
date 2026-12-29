#include "Game/Fight/Display/FightCamera.hpp"

#include "Engine/Assets/Assets.hpp"

#include <algorithm>
#include <string>

namespace game {
namespace {

constexpr int near = 0;
constexpr int far = 1;
constexpr int first_near_palette = 2;
constexpr int stage_with_other_places = 2;  // its near picture is smaller and its far one larger

}  // namespace

FightCamera::FightCamera(const ScreenTools& tools, const FightData& data, const FightSight& sight, int stage)
    : tools_(tools), data_(data), sight_(sight), stage_(stage) {}

void FightCamera::begin() {
    engine::Display& display = tools_.display;
    display.begin_with_turned();
    display.place(near, {.tiles = 1, .map = 4, .priority = 3, .wide = true, .high = true});
    display.place(far, {.tiles = stage_ == stage_with_other_places ? 2 : 3, .map = 28, .priority = 3, .wide = true, .high = true});
    const std::string name = "fights/stage-" + std::to_string(stage_);
    engine::Picture front = tools_.assets.picture(name + "-near");
    engine::Picture back = tools_.assets.picture(name + "-far");
    const int first_far_palette = first_near_palette + static_cast<int>(front.colours.size()) / 16;
    // At once: the screen is white meanwhile. The other colours stay as they are.
    using When = engine::Palettes::When;
    tools_.palettes.load_background(front.colours, first_near_palette * 16, When::only_now);
    tools_.palettes.load_background(back.colours, first_far_palette * 16, When::only_now);
    tools_.palettes.keep_shown_background(first_near_palette * 16);
    front.colours.clear();
    back.colours.clear();
    display.show(back, far, first_far_palette);
    display.show(front, near, first_near_palette);
}

bool FightCamera::step(const Input&) {
    find_goal();
    follow();
    show();
    return true;
}

void FightCamera::find_goal() {
    struct Seen {
        int x, y, weight;
    };
    const auto see = [&](int side) {
        const FighterSight fighter = sight_.fighter(side);
        const int over_feet = fighter.in_air ? data_.fighter(fighter.character).shape_in_air.top : 0;
        return Seen{fighter.x >> 8, (fighter.y >> 8) - over_feet, fighter.weight};
    };
    Seen first = see(0);
    Seen second = see(1);
    if (first.weight == FighterSight::not_there) {
        first.x = second.x;
    } else if (second.weight == FighterSight::not_there) {
        second.x = first.x;
    } else {
        const int way = first.x > second.x ? 1 : -1;
        first.x += way * data_.fighter(sight_.fighter(0).character).shape.right;
        second.x -= way * data_.fighter(sight_.fighter(1).character).shape.right;
    }
    goal_.x = std::clamp(((first.x + second.x) >> 1) - 120, 0, widest);
    const int followed = first.weight == second.weight ? std::max(first.y, second.y) : first.weight > second.weight ? first.y : second.y;
    goal_.y = std::clamp(followed - 80, 0, lowest);
}

void FightCamera::follow() {
    constexpr int fastest_fall = 12;
    place_.x = (place_.x * 7 + goal_.x) >> 3;
    place_.y += std::clamp(((goal_.y + place_.y) >> 1) - place_.y, -fastest_fall, fastest_fall);
    if (shake_left_ > 0) --shake_left_;
    const Shakes::Jump jump = data_.shakes.jump(shake_, shake_left_);
    place_.x = std::clamp(place_.x + jump.x, 0, widest);
    place_.y = std::clamp(place_.y + jump.y, 0, lowest);
}

void FightCamera::show() const {
    constexpr int far_picture_ends = 118;  // the first stage has a sky that goes up further
    tools_.display.scroll(near, place_.x, place_.y);
    tools_.display.scroll(far, place_.x, place_.y * 2 / 3 + (stage_ == 0 ? 0 : far_picture_ends));
}

void FightCamera::shake(int kind) {
    shake_ = kind;
    shake_left_ = data_.shakes.steps(kind);
}

void FightCamera::shake_for(int kind, int steps) {
    if (sight_.stopped()) return;
    shake_ = kind;
    shake_left_ = steps;
}

}  // namespace game
