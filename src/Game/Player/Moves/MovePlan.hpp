#pragma once
// What a character does with a button, as data: how a move begins, which blow it is, and for the plain ones how it goes on. Tools/Assets/player_moves.py says what the names mean.
#include "Engine/Assets/Formats/Json.hpp"
#include "Game/Player/PlayerSheet.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace game {

struct MovePlan {
    // `unless_on_cloud`: it ends, but not while a cloud carries him
    enum class Keeps : std::uint8_t { goes_on, begins, ends, unless_on_cloud };
    enum class Animation : std::uint8_t { again, goes_on, from_start, age };
    enum class Rise : std::uint8_t { goes_on, halved, halved_less, limited, limited_and_stands, set };
    enum class Counts : std::uint8_t { nowhere, on_ground, in_air, by_place, everywhere, once_in_air };
    enum class Next : std::uint8_t { strike, jump, wave };

    struct Changes {
        std::optional<bool> runs;  // only if he does, or does not
        int from_blow = 0;
        bool half = false;
        bool half_push = false;
        int power = 0;
        std::optional<int> power_is;
        std::optional<int> push_x_is, push_y_is;
        int push_x = 0, push_y = 0;
        std::uint32_t adds = 0;
        std::uint32_t without = 0;
    };
    struct Strike {
        int number = 0;
        bool by_setting = false;  // of the difficulty
        Changes changes;
        std::vector<Changes> then;
    };
    struct Cries {
        int one_time_in = 0;  // 0: never
        PlayerSheet::Cries who = PlayerSheet::Cries::never;
        bool special = false;
    };
    struct Push {
        int from, to;  // the age of the animation
        int speed;
        std::optional<bool> runs;
        int from_blow = 0;
        bool only = false;  // he does not slow down at the same time
    };
    struct Shock {
        int stop = 0;
        int shake = 0;
        bool first = false;  // even before he can do something else
    };

    MovePlan(std::string name, const engine::Json& one);

    std::string name;
    std::string kind;
    std::string goes_on_as;  // another one, if not empty

    int look;
    Animation animation = Animation::again;
    bool turns;
    std::optional<int> gravity, fastest_fall;
    bool usual_gravity = false;
    Keeps dash = Keeps::goes_on;
    Keeps falls = Keeps::goes_on;
    Keeps floats = Keeps::unless_on_cloud;
    bool ends_box;
    Rise rise = Rise::goes_on;
    std::optional<int> speed_x, speed_y;
    int least_speed;
    std::optional<Strike> strike;
    std::vector<int> sounds;
    Cries cries;
    Counts counts = Counts::nowhere;
    std::array<int, 3> paces{16, 16, 16};  // usual, when he runs, from the second blow on
    bool notes_air;
    bool shows;  // he was hidden, and can be hit again
    bool is_safe;
    bool sends;
    bool takes_charge;
    int costs;
    int flash;

    // How a plain blow goes on
    bool in_air;
    bool brakes_fast;
    int brakes_from;
    bool dash_ends;
    bool waits_for_box;
    bool notes_box;
    std::vector<Next> next;
    std::uint32_t no_strike_with;  // an ability
    bool strikes_first_only;
    std::vector<Push> pushes;
    Shock shock;
    int looks;  // one after the other

    // The rest, for those that are code of their own
    engine::Json more;
};

// Which move answers a button
struct Answer {
    enum class Button : std::uint8_t { strike, guard, jump };
    enum class Where : std::uint8_t { anywhere, ground, air, falling };
    struct Range {
        int from, to;
        bool has(int value) const { return value >= from && value <= to; }
    };

    explicit Answer(const engine::Json& one);

    std::string move;
    Button button = Button::strike;
    Where where = Where::anywhere;
    std::uint16_t held = 0;
    std::string doing;
    std::vector<std::string> not_doing;
    std::optional<Range> blows, blows_on_ground, blows_in_air;
    int energy;
    std::uint32_t needs;
    std::optional<int> counts_as;
    bool runs, can_catch, charges, is_odd, not_in_small_games;
};

}  // namespace game
