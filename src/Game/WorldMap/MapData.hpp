#pragma once
// The map of the world as it is written in the converted data: its places, the ways between them, and what can be done where.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace game {

// Who travels: Goku or Krillin through his story, or somebody who may go everywhere and chooses a level
enum class Journey : std::uint8_t { goku, krillin, free };

enum class Heading : std::uint8_t { up, down, left, right, up_left, down_left, up_right, down_right };

struct MapPoint {
    int x = 0;
    int y = 0;
};

struct MapBox {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

struct MapWay {
    int to = 0;
    int path = 0;
    bool forward = true;  // along the path or backwards
    bool mirrored = false;  // the figure on it
    std::vector<Heading> headings;
};

struct MapPath {
    std::vector<MapPoint> points;
    std::vector<MapBox> covers;  // what hides it as long as it is closed
};

struct MapGoal {
    enum class Kind : std::uint8_t { level, fight, scene };
    Kind kind = Kind::scene;
    int number = 0;
};

struct MapPlace {
    MapPoint at;
    std::size_t sprite = 0;
    engine::AnimationName name;
    std::vector<engine::AnimationName> choices;  // their names, if there are several
    std::vector<int> marks;
    std::vector<int> next_scenes;  // of the first choice and so on: what comes after the level, 0: nothing
    std::vector<MapWay> ways;      // none: the place is not on this journey
    std::vector<MapGoal> goals;
};

// How far a story is
struct MapProgress {
    int place = 0;
    std::optional<int> next;  // the place that is new
    std::vector<int> shown;   // places that are known
    std::vector<int> closed;  // paths
};

class MapData {
public:
    MapData(const engine::Json& table, Journey journey);

    Journey journey() const { return journey_; }
    bool is_story() const { return journey_ != Journey::free; }
    const std::vector<MapPlace>& places() const { return places_; }
    const MapPlace& place(int number) const { return places_.at(static_cast<std::size_t>(number)); }
    const MapPath& path(int number) const { return paths_.at(static_cast<std::size_t>(number)); }
    // One row for each level of the story; nothing for the free journey
    const MapProgress& progress(int row) const { return progress_.at(static_cast<std::size_t>(row)); }

    // nullptr if there is none
    const MapWay* way(int from, int to) const;
    const MapWay* way(int from, Heading heading) const;

    // Whether the player chooses between several goals there; the story brings the second one later than the first
    bool has_choice(int place, int row) const;
    const MapGoal& goal(int place, int row, int choice) const;
    // Which level of the story a place stands for when so many are done
    int level_of(int place, int choice, int levels_done) const;

private:
    // A place to which the story comes back
    struct Return {
        int place;
        int second_from;  // the row from which on the second goal counts
        int both_from;    // and from which on the player can choose
        int first_level;
        int second_level;
    };
    const Return* return_to(int place) const;

    Journey journey_;
    std::vector<MapPlace> places_;
    std::vector<MapPath> paths_;
    std::vector<MapProgress> progress_;
};

}  // namespace game
