#pragma once
// What the game knows about the things in its levels: how strong they are, what their strikes do, how they look and move.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"
#include "Game/Things/Body.hpp"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace game {

struct Strike {
    std::uint32_t does = 0;  // see Touchable::Power
    int push_x = 0;
    int push_y = 0;
    int power = 0;
    int power_step = 0;  // more for each step of the difficulty
};

// A part of a way that somebody goes by himself
struct PathStep {
    enum class Effect : std::uint8_t { none = 0, strongest_shake = 7, flash = 8 };
    int speed_x = 0;
    int speed_y = 0;
    int steps = 0;
    std::optional<int> look;
    bool again = false;  // from the first one
    bool ends = false;
    bool turns = false;
    bool hidden = false;
    bool repeats = false;  // its animation
    bool same_for_both_sides = false;
    bool keeps_speed_x = false;
    bool keeps_speed_y = false;
    int sound = 0;   // 0: none
    int effect = 0;  // 1 to 7: the screen shakes, 8: it flashes
};
using Path = std::vector<PathStep>;
// The animation for each step of what somebody does
using Looks = std::vector<engine::AnimationName>;

// Colours that change
struct Flicker {
    struct Row {
        std::optional<int> kept;  // otherwise from this animation
        engine::AnimationName colours_of;
        int steps = 0;
    };
    std::vector<Row> rows;
    bool ends = false;  // with the last one, otherwise that comes only when it is stopped
};

// What comes out of a rock: how many of 16 times
struct FindsInRocks {
    int invincible = 0;
    int time = 0;
    int points = 0;
};

// Where the levels lead. -1: back to the map
struct LevelCourseData {
    struct Station {
        int level = 0;
        int scene = 0;
    };
    std::map<int, Body::Pair> scene_places;  // where the player stands when this scene begins a level, in pixels
    std::map<int, int> first_scenes;         // for the levels that have one
    std::vector<Station> boss_parade;
};

// An enemy in the small game with small fry
struct Wave {
    int kind = 0;
    int variant = 0;
    int colour = 0;
    int level = 0;
    int side = 0;  // see Maker::Side
    std::uint32_t flags = 0;
    bool is_strong = false;
    bool next_comes_at_once = false;
    bool has_helpers = false;  // it waits for the others to go, and then somebody comes to help the strong ones
    bool is_end = false;
};
struct Waves {
    std::vector<Wave> all;
    std::vector<std::vector<Wave>> helpers;  // for each that has some
};

// What Korin likes to do. Every list has a number for each strength.
struct KorinHabits {
    using Numbers = std::vector<int>;
    struct Range {
        Numbers from;
        Numbers more;  // a random number below this comes on top
    };
    struct Leap {
        Range speed;
        Range lift;
    };
    struct Flight {
        Range x;
        Range y;
        Leap leap;
    };
    enum class Does : std::uint8_t { nothing, wait, hop, run_away, run_past, fly, fall, turn, vanish, vanish_in_air };
    struct Choice {
        Does does = Does::nothing;
        Numbers of_16;  // how many of 16 times
    };
    Numbers standing_shadows;
    Numbers flying;  // how many of him, together with himself
    Numbers rest;    // steps, after he has come back
    Numbers flight;  // steps
    Numbers runs_high;  // of 16 times
    Range waits;
    Range shadow_height;
    Leap hop;
    Leap run;
    Leap high_run;
    Flight own_flight;
    Flight shadow_flight;
    std::vector<int> trembling;  // while he comes and goes
    std::map<std::string, std::vector<Choice>> choices;  // for each situation
};

// The whole picture flashes
struct FlashStep {
    enum class Seen : std::uint8_t { everything, sprites, nothing };
    int colour = 0;  // behind everything
    Seen seen = Seen::everything;
    int steps = 0;  // 0: the end
};

// How a spark flies away
struct SparkWay {
    Body::Pair speed;
    Body::Pair slowing;
};

class ThingData {
public:
    explicit ThingData(const engine::Assets& assets);

    static constexpr int kinds = 100;  // that have a health
    int health(int kind, int difficulty) const { return health_.at(static_cast<std::size_t>(kind)).at(static_cast<std::size_t>(difficulty)); }
    int defence(int kind, int difficulty) const;
    int points(int kind) const;  // for the player who beats it
    const Strike& strike(int number) const { return strikes_.at(static_cast<std::size_t>(number)); }
    // Up and down, for somebody who stays in the air
    int hovering(int time) const { return hovering_.at(static_cast<std::size_t>(time % static_cast<int>(hovering_.size()))); }
    // Of somebody who was hit, by the steps since then
    int shaking(int step) const { return shaking_.at(static_cast<std::size_t>(step)); }
    // Of some kinds: for each step, or by chance
    const std::vector<int>& numbers(const std::string& name) const { return numbers_.at(name); }
    const std::vector<Body::Pair>& burst() const { return burst_; }  // where its parts come, in pixels

    const std::vector<SparkWay>& sparks() const { return sparks_; }

    const FindsInRocks& finds_in_rocks(bool in_story) const { return finds_in_rocks_[in_story ? 0 : 1]; }

    const LevelCourseData& course() const { return course_; }
    const Waves& waves(bool on_the_clock) const { return waves_[on_the_clock ? 1 : 0]; }
    const KorinHabits& korin() const { return korin_; }
    // How far the picture is away in each step of a shake
    const std::vector<Body::Pair>& shake(const std::string& name) const { return shakes_.at(name); }
    const std::vector<FlashStep>& flash(const std::string& name) const { return flashes_.at(name); }

    // They stay as long as this
    const Flicker& flicker(const std::string& name) const { return flickers_.at(name); }
    const Looks& looks(const std::string& name) const { return looks_.at(name); }
    const Path& path(const std::string& name) const { return paths_.at(name); }
    // The figure for each of the colours that a kind has
    int figure(const std::string& name, int colour) const { return figures_.at(name).at(static_cast<std::size_t>(colour)); }

private:
    std::vector<std::array<int, 3>> health_;
    std::vector<std::array<int, 2>> defence_;
    std::vector<int> enemy_points_;
    std::vector<int> boss_points_;
    std::vector<Strike> strikes_;
    std::vector<int> hovering_;
    std::vector<int> shaking_;
    std::vector<Body::Pair> burst_;
    std::vector<SparkWay> sparks_;
    std::map<std::string, std::vector<int>> numbers_;
    std::array<FindsInRocks, 2> finds_in_rocks_;
    LevelCourseData course_;
    std::array<Waves, 2> waves_;
    KorinHabits korin_;
    std::map<std::string, std::vector<Body::Pair>> shakes_;
    std::map<std::string, std::vector<FlashStep>> flashes_;
    std::map<std::string, Flicker> flickers_;
    std::map<std::string, Looks> looks_;
    std::map<std::string, Path> paths_;
    std::map<std::string, std::vector<int>> figures_;
};

}  // namespace game
