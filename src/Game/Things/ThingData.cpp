#include "Game/Things/ThingData.hpp"

#include <algorithm>

namespace game {
namespace {

using engine::Json;

std::vector<int> all_numbers(const Json& list) {
    std::vector<int> result;
    for (const Json& one : list.list()) result.push_back(one.whole());
    return result;
}

template <std::size_t count>
std::vector<std::array<int, count>> rows(const Json& list) {
    std::vector<std::array<int, count>> result;
    for (const Json& row : list.list()) std::ranges::copy(all_numbers(row), result.emplace_back().begin());
    return result;
}

Body::Pair pair(const Json& list) { return {list.list().at(0).whole(), list.list().at(1).whole()}; }

PathStep path_step(const Json& file) {
    const auto is = [&](const char* flag) { return std::ranges::any_of(file["flags"].list(), [&](const Json& one) { return one.text() == flag; }); };
    return {.speed_x = pair(file["speed"]).x,
            .speed_y = pair(file["speed"]).y,
            .steps = file["steps"].whole(),
            .look = file["look"].empty() ? std::nullopt : std::optional(file["look"].whole()),
            .again = is("again"),
            .ends = is("ends"),
            .turns = is("turns"),
            .hidden = is("hidden"),
            .repeats = is("repeats"),
            .same_for_both_sides = is("same_for_both_sides"),
            .keeps_speed_x = is("keeps_speed_x"),
            .keeps_speed_y = is("keeps_speed_y"),
            .sound = file["sound"].whole(),
            .effect = file["effect"].whole()};
}

Flicker read_flicker(const Json& file) {
    Flicker result{.rows = {}, .ends = file["ends"].yes()};
    for (const Json& row : file["rows"].list()) {
        Flicker::Row& to = result.rows.emplace_back();
        to.steps = row["steps"].whole();
        if (const Json* const kept = row.find("kept"); kept != nullptr)
            to.kept = kept->whole();
        else
            to.colours_of = {static_cast<std::uint16_t>(pair(row["colours_of"]).x), static_cast<std::uint8_t>(pair(row["colours_of"]).y)};
    }
    return result;
}

FindsInRocks finds(const Json& list) { return {list.list().at(0).whole(), list.list().at(1).whole(), list.list().at(2).whole()}; }

LevelCourseData read_course(const Json& file) {
    LevelCourseData course;
    for (const auto& [scene, spot] : file["scene_places"].members()) course.scene_places[std::stoi(scene)] = pair(spot);
    for (const auto& [level, scene] : file["first_scenes"].members()) course.first_scenes[std::stoi(level)] = scene.whole();
    for (const Json& station : file["boss_parade"].list()) course.boss_parade.push_back({station["level"].whole(), station["scene"].whole()});
    return course;
}

Wave read_wave(const Json& file) {
    const auto is = [&](const char* what) { return std::ranges::any_of(file["is"].list(), [&](const Json& one) { return one.text() == what; }); };
    return {.kind = file["kind"].whole(),
            .variant = file["variant"].whole(),
            .colour = file["colour"].whole(),
            .level = file["level"].whole(),
            .side = file["side"].whole(),
            .flags = static_cast<std::uint32_t>(file["flags"].whole()),
            .is_strong = is("strong"),
            .next_comes_at_once = is("next_at_once"),
            .has_helpers = is("has_helpers"),
            .is_end = is("end")};
}

Waves read_waves(const Json& file) {
    Waves waves;
    for (const Json& wave : file["all"].list()) waves.all.push_back(read_wave(wave));
    for (const Json& set : file["helpers"].list()) {
        auto& helpers = waves.helpers.emplace_back();
        for (const Json& wave : set.list()) helpers.push_back(read_wave(wave));
    }
    return waves;
}

KorinHabits::Does read_does(const std::string& name) {
    using Does = KorinHabits::Does;
    static const std::map<std::string, Does> all{{"nothing", Does::nothing}, {"wait", Does::wait}, {"hop", Does::hop}, {"run_away", Does::run_away},
                                                 {"run_past", Does::run_past}, {"fly", Does::fly}, {"fall", Does::fall}, {"turn", Does::turn},
                                                 {"vanish", Does::vanish}, {"vanish_in_air", Does::vanish_in_air}};
    return all.at(name);
}

KorinHabits read_korin(const Json& file) {
    const auto range = [&](const std::string& name) { return KorinHabits::Range{all_numbers(file[name]["from"]), all_numbers(file[name]["more"])}; };
    const auto leap = [&](const std::string& name) { return KorinHabits::Leap{range(name + "_speed"), range(name + "_lift")}; };
    const auto flight = [&](const std::string& name) { return KorinHabits::Flight{range(name + "_x"), range(name + "_y"), leap(name)}; };
    KorinHabits korin{.standing_shadows = all_numbers(file["standing_shadows"]),
                      .flying = all_numbers(file["flying"]),
                      .rest = all_numbers(file["rest"]),
                      .flight = all_numbers(file["flight"]),
                      .runs_high = all_numbers(file["runs_high"]),
                      .waits = range("waits"),
                      .shadow_height = range("shadow_height"),
                      .hop = leap("hop"),
                      .run = leap("run"),
                      .high_run = leap("high_run"),
                      .own_flight = flight("own"),
                      .shadow_flight = flight("shadow"),
                      .trembling = all_numbers(file["trembling"]),
                      .choices = {}};
    for (const auto& [situation, choices] : file["choices"].members()) {
        auto& all = korin.choices[situation];
        for (const Json& choice : choices.list()) all.push_back({read_does(choice["does"].text()), all_numbers(choice["of_16"])});
    }
    return korin;
}

}  // namespace

ThingData::ThingData(const engine::Assets& assets) {
    const Json file = assets.table("things");
    health_ = rows<3>(file["health"]);
    defence_ = rows<2>(file["defence"]);
    enemy_points_ = all_numbers(file["points"]["enemies"]);
    boss_points_ = all_numbers(file["points"]["bosses"]);
    for (const Json& strike : file["strikes"].list())
        strikes_.push_back({.does = static_cast<std::uint32_t>(strike["does"].number()), .push_x = pair(strike["push"]).x, .push_y = pair(strike["push"]).y,
                            .power = strike["power"].whole(), .power_step = strike["power_step"].whole()});
    hovering_ = all_numbers(file["hovering"]);
    shaking_ = all_numbers(file["shaking"]);
    for (const Json& place : file["burst"].list()) burst_.push_back(pair(place));
    for (const Json& way : file["sparks"].list()) sparks_.push_back({pair(way["speed"]), pair(way["slowing"])});
    for (const auto& [name, list] : file["numbers"].members()) numbers_[name] = all_numbers(list);
    finds_in_rocks_ = {finds(file["finds_in_rocks"]["story"]), finds(file["finds_in_rocks"]["alone"])};
    course_ = read_course(assets.table("level-course"));
    const Json waves = assets.table("waves");
    waves_ = {read_waves(waves["endless"]), read_waves(waves["on-the-clock"])};
    korin_ = read_korin(assets.table("korin"));
    const Json shocks = assets.table("shocks");
    for (const auto& [name, places] : shocks["shakes"].members())
        for (const Json& place : places.list()) shakes_[name].push_back(pair(place));
    for (const auto& [name, steps] : shocks["flashes"].members())
        for (const Json& step : steps.list())
            flashes_[name].push_back({.colour = step["colour"].whole(), .seen = static_cast<FlashStep::Seen>(step["seen"].whole()), .steps = step["steps"].whole()});
    for (const auto& [name, one] : file["flickers"].members()) flickers_[name] = read_flicker(one);
    for (const auto& [name, list] : file["looks"].members())
        for (const Json& look : list.list())
            looks_[name].push_back({static_cast<std::uint16_t>(pair(look).x), static_cast<std::uint8_t>(pair(look).y)});
    for (const auto& [name, list] : file["figures"].members()) figures_[name] = all_numbers(list);
    for (const auto& [name, list] : file["paths"].members())
        for (const Json& step : list.list()) paths_[name].push_back(path_step(step));
}

int ThingData::defence(int kind, int difficulty) const {
    const auto& [usual, more] = defence_.at(static_cast<std::size_t>(kind));
    return usual + more * difficulty;
}

int ThingData::points(int kind) const {
    constexpr int first_boss = 50;
    return kind < first_boss ? enemy_points_.at(static_cast<std::size_t>(kind)) : boss_points_.at(static_cast<std::size_t>(kind - first_boss));
}

}  // namespace game
