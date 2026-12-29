#include "Game/Talks/AllActs.hpp"

#include <algorithm>
#include <map>

namespace game {

void TalkActs::come(int) { press(0); }

void TalkActs::hand_over() {
    PlayerState& it = me();
    Point& shift = around().camera_shift();
    it.camera_shift.x = it.camera_goal.x = static_cast<std::int16_t>(shift.x);
    shift.x = 0;
}

bool TalkActs::walk_right(int beyond) {
    const bool there = me().place.x > beyond;
    press(there ? 0 : key::right);
    return there;
}

bool TalkActs::walk_left(int beyond) {
    const bool there = me().place.x <= beyond;
    press(there ? 0 : key::left);
    return there;
}

void TalkActs::look(int look, bool repeats) {
    me().action = static_cast<std::int16_t>(look);
    me().flags.repeats = repeats;
}

void TalkActs::pose(int look, bool repeats) {
    player().start(Act::watch_scene);
    me().action = static_cast<std::int16_t>(look);
    if (repeats) me().flags.repeats = true;
}

bool TalkActs::move_camera_x(int by, int limit) {
    Point& shift = around().camera_shift();
    if (by > 0 ? shift.x > limit : shift.x < limit) return false;
    camera_.x += by;
    shift.x = camera_.x >> 8;
    return true;
}

bool TalkActs::move_camera_y(int by, int limit) {
    Point& shift = around().camera_shift();
    if (by > 0 ? shift.y > limit : shift.y < limit) return false;
    camera_.y += by;
    shift.y = camera_.y >> 8;
    return true;
}

void TalkActs::glide(int& parts, int& shift, int by, int goal) {
    if (by > 0 ? shift >= goal : shift <= goal) return;
    parts = by > 0 ? std::min(parts + by, goal * 256) : std::max(parts + by, goal * 256);
    shift = parts >> 8;
}

bool TalkActs::close_usually(int step, int lasts) {
    const bool gone = bars().go();
    bars().draw();
    press(0);
    return step >= lasts && gone;
}

// Others have set one before, and it has to be one sixteenth further than it would be
void TalkActs::begin_shade(engine::Display::Shade shade, int speed) {
    around().tools().display.forget_shade();
    fade_.begin_out(shade, {.speed = speed, .keeps_others = true});
    fade_.step();
}

std::unique_ptr<TalkActs> make_talk_acts(int talk, const TalkActs::Stage& stage) {
    static const std::map<int, talks::MakeActs> all{
        {4, talks::yamcha},           {27, talks::bear_thief},     {30, talks::oolong},       {34, talks::pilaf},           {43, talks::waiting},
        {44, talks::white},           {45, talks::mayor},          {49, talks::blue},         {55, talks::climb},           {56, talks::way_to_the_army},
        {62, talks::tambourine},      {63, talks::end_of_tambourine}, {67, talks::king_piccolo}, {79, talks::stone_of_krillin}, {80, talks::stubborn_guy},
        {81, talks::end_of_climb},    {82, talks::pilafs_machines}, {83, talks::fall},         {84, talks::kamehameha_lesson},
    };
    return all.at(talk)(stage);
}

}  // namespace game
