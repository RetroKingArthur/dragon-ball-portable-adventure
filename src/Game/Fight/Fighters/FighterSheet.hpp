#pragma once
// What one of the characters can do in a fight: speeds, rows of blows, voices. The same for all are only the ways to be thrown about.
#include "Engine/Assets/Formats/Json.hpp"

#include <array>
#include <vector>

namespace game {

struct FighterShape {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

// A frame of a move: how long, what can be hit, what hits
struct MoveFrame {
    int time = 0;  // steps
    int next = 0;  // from this one on
    FighterShape body;
    FighterShape blow;
    int power = 0;
    std::uint32_t meaning = 0;  // of the blow, see box
};

struct Speeds {
    int x = 0;  // forward, in 1/256 pixels a step
    int y = 0;
    int counter = 0;  // for the state that begins with it
    int change_x = 0;
    int change_y = 0;
    int most_x = 0;
    int least_x = 0;
    int most_y = 0;
    int least_y = 0;
};

struct FighterSheet {
    enum Way : std::uint8_t { walk_forward, walk_back, dash_forward, dash_back, jump, jump_high, jump_far, hover, end_storm, ways };
    enum Row : std::uint8_t { forward, back, up, down, plain, rows };
    static constexpr int no_blow = -1;
    // The variants of the animation for blows that follow each other, for each direction
    using Blows = std::vector<std::vector<int>>;

    explicit FighterSheet(const engine::Json& one);

    bool jumps_again = false;
    bool hovers = false;
    bool climbs = false;
    bool storms = false;  // out of a dash, with a blow
    bool charges = false;
    bool storm_has_own_time = false;
    int normal = 0;  // the numbers of his two animations
    int special = 0;
    std::array<Speeds, ways> speeds;
    Blows blows;
    Blows blows_in_air;
    struct Moves {
        std::vector<std::size_t> first;  // frame of each variant
        std::vector<MoveFrame> frames;
    };
    Moves moves;
    Moves special_moves;
    struct Charge {
        int begins = 0;  // variants
        int goes_on = 0;
        int effect = 0;  // the first one; none: -1
        int x = 0;       // its place
        int y = 0;
        std::vector<int> sounds;  // by level
    } charge;
    struct Storm {
        int begins = 0;
        int goes_on = 0;
        int ends = 0;
        int steps = 0;
    } storm;
    // The five ways to fire: up and down in the air, ahead in the air, up on the ground, ahead on the ground
    static constexpr int aims = 5;
    struct Waves {
        bool aims_by_orders = false;  // or only ahead
        int glow = 0;                 // the effect while he aims; 0: none
        int glow_steps = 0;           // 0: all the time
        int family = 0;               // see WaveFamily
        struct Aim {
            int begins = 0;  // variants
            int fires = 0;
            int ends = 0;
            int x = 0;       // where the beam begins
            int y = 0;
        };
        std::array<Aim, aims> aim;
    };
    Waves waves;  // only if he charges
    struct Voices {
        std::vector<int> blows;  // two in turn; empty: he has no voice
        int last_blow = 0;       // of a row
        std::array<int, 2> waves{};  // of the small ones, of the strongest
        int falls = 0;
        int wins = 0;
        int wins_after = 0;  // steps
    } voices;
};

struct FighterSheets {
    // Ways that do not depend on the character
    enum Common : std::uint8_t {
        still, is_beaten, guards, flies_away, is_slammed, is_gripped, struck_in_air, struck, holds_out, after_broken_guard, after_blow, drops_from_wall, unused, wave, leaves_wall, climbs_wall, drops, commons
    };
    explicit FighterSheets(const engine::Json& table);
    const FighterSheet& of(int character) const { return sheets.at(static_cast<std::size_t>(character)); }

    std::array<Speeds, commons> common;
    enum Great : std::uint8_t { tien_rises, goku_dives, nam_rises, nam_falls, nam_bounces, greats };
    std::array<Speeds, greats> great;
    FighterShape nams_box;
    std::vector<FighterSheet> sheets;
};

}  // namespace game
