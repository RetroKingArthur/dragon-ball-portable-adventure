#include "Game/WorldMap/MapData.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <string>

namespace game {
namespace {

const char* name_of(Journey journey) {
    switch (journey) {
    case Journey::goku: return "goku";
    case Journey::krillin: return "krillin";
    case Journey::free: break;
    }
    return "free";
}

std::vector<int> read_numbers(const engine::Json& list) {
    std::vector<int> numbers;
    for (const engine::Json& number : list.list()) numbers.push_back(number.whole());
    return numbers;
}

MapPoint read_point(const engine::Json& pair) { return {pair.list().at(0).whole(), pair.list().at(1).whole()}; }

engine::AnimationName read_name(const engine::Json& pair) {
    return {static_cast<std::uint16_t>(pair.list().at(0).whole()), static_cast<std::uint8_t>(pair.list().at(1).whole())};
}

Heading read_heading(const std::string& text) {
    static constexpr std::array<std::string_view, 8> names{"up", "down", "left", "right", "up-left", "down-left", "up-right", "down-right"};
    return static_cast<Heading>(std::ranges::find(names, text) - names.begin());
}

MapPlace read_place(const engine::Json& entry, bool story) {
    MapPlace place{.at = read_point(entry["at"]),
                   .sprite = static_cast<std::size_t>(entry["sprite"].whole()),
                   .name = read_name(entry["name"]),
                   .choices = {},
                   .marks = read_numbers(entry["marks"][story ? "story" : "free"]),
                   .next_scenes = read_numbers(entry["next_scenes"]),
                   .ways = {},
                   .goals = {}};
    if (const engine::Json* choices = entry.find("choices"); choices != nullptr)
        for (const engine::Json& choice : choices->list()) place.choices.push_back(read_name(choice));
    return place;
}

MapWay read_way(const engine::Json& entry) {
    MapWay way{.to = entry["to"].whole(), .path = entry["path"].whole(), .forward = entry["forward"].yes(), .mirrored = entry["mirrored"].yes(), .headings = {}};
    for (const engine::Json& heading : entry["directions"].list()) way.headings.push_back(read_heading(heading.text()));
    return way;
}

MapGoal read_goal(const engine::Json& entry) {
    const auto& [kind, number] = entry.members().at(0);
    return {kind == "level" ? MapGoal::Kind::level : kind == "fight" ? MapGoal::Kind::fight : MapGoal::Kind::scene, number.whole()};
}

MapPath read_path(const engine::Json& entry) {
    MapPath path;
    for (const engine::Json& point : entry["points"].list()) path.points.push_back(read_point(point));
    for (const engine::Json& cover : entry["covers"].list()) {
        const auto edges = read_numbers(cover);
        path.covers.push_back({edges.at(0), edges.at(1), edges.at(2), edges.at(3)});
    }
    return path;
}

}  // namespace

MapData::MapData(const engine::Json& table, Journey journey) : journey_(journey) {
    const engine::Json& story = table["stories"][name_of(journey)];
    for (const engine::Json& entry : table["places"].list()) {
        MapPlace& place = places_.emplace_back(read_place(entry, is_story()));
        const std::size_t number = places_.size() - 1;
        for (const engine::Json& way : story["ways"].list().at(number).list()) place.ways.push_back(read_way(way));
        for (const engine::Json& goal : story["goals"].list().at(number).list()) place.goals.push_back(read_goal(goal));
    }
    for (const engine::Json& entry : table["paths"].list()) paths_.push_back(read_path(entry));
    if (!is_story()) return;
    for (const engine::Json& entry : story["progress"].list()) {
        const engine::Json& next = entry["next"];
        progress_.push_back({entry["place"].whole(), next.empty() ? std::nullopt : std::optional(next.whole()), read_numbers(entry["shown"]),
                             read_numbers(entry["closed"])});
    }
}

const MapWay* MapData::way(int from, int to) const {
    const auto& ways = place(from).ways;
    const auto found = std::ranges::find(ways, to, &MapWay::to);
    return found == ways.end() ? nullptr : &*found;
}

const MapWay* MapData::way(int from, Heading heading) const {
    const auto& ways = place(from).ways;
    const auto found = std::ranges::find_if(ways, [&](const MapWay& way) { return std::ranges::find(way.headings, heading) != way.headings.end(); });
    return found == ways.end() ? nullptr : &*found;
}

const MapData::Return* MapData::return_to(int place) const {
    // At the first of Goku's three only one level has the second goal, and there is never a choice. The last ones have no levels of their own.
    static constexpr std::array<Return, 3> of_goku{{{1, 5, 6, 1, 5}, {7, 13, 14, 6, 13}, {11, 11, 11, 0, 0}}};
    static constexpr std::array<Return, 2> of_krillin{{{7, 12, 13, 5, 12}, {11, 10, 10, 0, 0}}};
    const auto all = journey_ == Journey::goku ? std::span<const Return>(of_goku) : std::span<const Return>(of_krillin);
    const auto found = std::ranges::find(all, place, &Return::place);
    return found == all.end() ? nullptr : &*found;
}

bool MapData::has_choice(int place, int row) const {
    const MapPlace& here = this->place(place);
    if (here.choices.empty()) return false;
    return !is_story() || row >= return_to(place)->both_from;
}

const MapGoal& MapData::goal(int place, int row, int choice) const {
    const auto& goals = this->place(place).goals;
    if (goals.size() == 1) return goals.front();
    if (has_choice(place, row)) return goals.at(static_cast<std::size_t>(choice));
    const Return& back = *return_to(place);
    return goals.at(row >= back.second_from && row < back.both_from ? 1 : 0);
}

int MapData::level_of(int place, int choice, int levels_done) const {
    if (place == 0) return 0;
    if (const Return* back = return_to(place); back != nullptr && back->second_level != 0) {
        const bool chooses = !this->place(place).choices.empty();
        const bool second = levels_done == back->second_from || (levels_done > back->second_from && chooses && choice != 0);
        return second ? back->second_level : back->first_level;
    }
    // The level after which the figure stands there
    const auto row = std::ranges::find(progress_, place, &MapProgress::place);
    return static_cast<int>(row - progress_.begin()) - 1;
}

}  // namespace game
