#include "Game/Things/Props/Gates.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Saving/Save.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int no_level = -1;  // the game goes back to the map
// The harbour of the first and of the second story: how far it reaches depends on where the player comes from
bool is_harbour(int level) { return level == 42 || level == 137; }
constexpr Area harbour{0x480, 32, 0x1376, 0x278};
constexpr int between_bosses = 167;

void only_to_be_there(ThingState& it) {
    it.flags.is_still = it.flags.goes_through = it.flags.no_hits = it.flags.never_falls = true;
}

}  // namespace

bool Entrance::enter() {
    set_up();
    look_at_player();
    start(&Entrance::wait_for_picture, 0);
    only_to_be_there(it());
    it().flags.hidden = it().flags.stays_when_far = true;
    hold_camera();
    LevelState::Flags& flags = around_.level().flags;
    flags.loser_goes_back = has(loser_goes_back) || has(loser_goes_back_here);
    if (has(loser_goes_back_here)) player().level_before = player().level;
    player().more().may_fall_out = has(may_fall);
    set_clock();
    if (player().entrance == place().colour) {
        bring_player();
        start_music();
        around_.placed_things().make_in_window();
    }
    if (!around_.shows_nothing()) end();
    return true;
}

void Entrance::hold_camera() {
    const auto& [x, y, width, height] = place().area;
    if (width == 0 && height == 0) return;
    if (is_harbour(player().level) && (around_.is_over() || player().entrance != 0)) return;
    const int left = place().x + x;
    const int top = place().y + y;
    around_.whole_level().camera_limits().add_now({left, top, left + width, top + height});
}

void Entrance::set_clock() {
    LevelState& level = around_.level();
    if (const int seconds = place().extra[2] | place().extra[3] << 8; seconds != 0) {
        level.flags.has_clock = true;
        if (level.seconds != 0 && !has(clock_starts_anew)) return;
        level.seconds = seconds;
        level.part_of_second = 0;
    } else {
        level.flags.has_clock = (level.mode.boss_parade || level.mode.small_fry) && player().level != between_bosses;
    }
}

void Entrance::bring_player() {
    PlayerState& who = player();
    who.place = it().place;
    who.place.y -= (who.bottom - 8) * parts_of_pixel;
    if (ThingState* const shield = around_.find(who.shield); shield != nullptr) shield->place = who.place;
    if (around_.is_over() && who.entrance == 0)
        choose_scene();
    else if (who.entrance != 0 && is_harbour(who.level))
        around_.whole_level().camera_limits().add_now(harbour);
    if (has(on_cloud)) {
        around_.level().flags.flies = true;
        around_.call_cloud();
    }
    who.flags.looks_left = has(looks_left);
}

// Some levels begin with a scene, and he stands where it needs him
void Entrance::choose_scene() {
    constexpr int is_shown_already = 81;
    PlayerState& who = player();
    if (who.next_scene == is_shown_already) who.next_scene = 0;
    const LevelCourseData& course = around_.data().course();
    if (who.next_scene == 0)
        if (const auto first = course.first_scenes.find(who.level); first != course.first_scenes.end()) who.next_scene = static_cast<std::uint8_t>(first->second);
    if (who.next_scene == 0) return;
    if (const auto where = course.scene_places.find(who.next_scene); where != course.scene_places.end()) {
        constexpr int on_the_ship = 56;
        constexpr int without_trail = 62;
        who.place = {where->second.x * parts_of_pixel, (where->second.y - (who.bottom - 8)) * parts_of_pixel};
        if (who.next_scene == on_the_ship) around_.whole_level().camera_limits().add_now(harbour);
        if (who.next_scene == without_trail) who.more().cloud_has_no_trail = true;
    }
    who.next_scene_then = 0;
}

void Entrance::start_music() {
    if (!around_.shows_nothing() && around_.level().flags.begun) {
        around_.play_music(it().level);
        it().timer = 1;
    }
    constexpr int silence = 0xff;
    player().song = static_cast<std::int8_t>(it().level != 0 ? it().level : silence);
}

void Entrance::wait_for_picture() {
    if (around_.shows_nothing()) return;
    if (it().timer != 0) around_.play_music(it().level);
    end();
}

bool Exit::enter() {
    set_up();
    look_at_player();
    if (has(is_seen)) {
        if (!give_picture(24, {153, 0}, InOrder{24})) return false;
    }
    start(&Exit::wait_for_player, 0);
    only_to_be_there(it());
    if (!has(is_seen)) it().flags.hidden = true;
    if (has(not_for_goku) && player().character == 0 && around_.level().mode.story) it().more().own_28 = true;
    return true;
}

bool Exit::is_reached() {
    const auto& [x, y, width, height] = place().area;
    if (width == 0 && height == 0) return true;
    const Body::Pair corner{(it().place.x >> 8) + x, (it().place.y >> 8) + y};
    if (opponent().shows_in(corner.x, corner.y, width, height)) return true;
    const ThingState* const shield = around_.find(player().shield);
    return shield != nullptr && shield->shows_in(corner.x, corner.y, width, height);
}

void Exit::wait_for_player() {
    const bool was_used = it().more().own_28;
    if (was_used) return;
    // It opens when so many of each group are beaten
    if (const std::array<int, 3> needed{place().extra[3], place().extra[2], place().extra[1]}; needed != std::array<int, 3>{}) {
        const auto beaten = around_.beaten();
        for (std::size_t i = 0; i < needed.size(); ++i)
            if (static_cast<std::int16_t>(beaten[i]) < needed[i]) return;
        return lead_away();
    }
    if (!is_reached()) return;
    if (has(only_with_up)) {
        constexpr std::uint16_t up = 0x40;
        constexpr int long_enough = 6;
        if ((player().held & up) != 0 && !around_.is_paused())
            it().timer = static_cast<std::int16_t>(it().timer + ((player().abilities & PlayerState::can_dash_in_air) != 0 ? 3 : 1));
        else
            it().timer = 0;
        if (it().timer <= long_enough) return;
    }
    lead_away();
}

void Exit::lead_away() {
    constexpr int scene_and_map = 12;
    PlayerState& who = player();
    const LevelState::Mode& mode = around_.level().mode;
    if (!around_.pose_player(place().variant, static_cast<std::int8_t>(place().colour))) return;
    around_.save().map_start = 1;
    if (has(to_fight) && who.character <= 1) {
        const bool is_goku = who.character == 0;
        if (who.level == 55 && !is_goku) who.next_fight = 20;
        if (who.level == 64 && !is_goku) who.next_fight = 16;
        if (who.level == 151) who.next_fight = 29;
        if (who.level == 155) who.next_fight = 25;
    }
    who.level = static_cast<std::int16_t>(has(ends_with_scene) && mode.chosen_level ? no_level : place().level);
    who.next_scene = place().extra[7];
    if (who.next_scene != 0) {
        who.next_scene_then = scene_and_map;
        if (has(ends_with_scene)) who.level = no_level;
        if (who.character == 0 && !mode.chosen_level && has(ends_for_goku)) who.more().leaves_for_good = true;
    }
    if (mode.boss_parade) lead_on_in_parade();
    if (!has(to_fight) && !who.more().leaves_for_good) around_.cheer_if_done();
    if (has(is_seen))
        it().more().own_28 = true;
    else
        it().flags.gone = true;
}

void Exit::lead_on_in_parade() {
    PlayerState& who = player();
    if (has(next_of_parade)) {
        const auto& stations = around_.data().course().boss_parade;
        ++who.exit;
        // Two of them are only for Goku and Krillin
        if (who.character > 1 && (who.exit == 1 || who.exit == 13)) ++who.exit;
        const auto& station = stations.at(who.exit);
        who.level = static_cast<std::int16_t>(station.level);
        who.next_scene = static_cast<std::uint8_t>(station.scene);
    } else {
        constexpr int last = 14;
        who.next_scene = 0;
        who.level = static_cast<std::int16_t>(static_cast<std::int8_t>(who.exit) > last ? no_level : between_bosses);
    }
}

}  // namespace game
