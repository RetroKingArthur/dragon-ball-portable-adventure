#pragma once
// What each of the 30 characters can do in the levels, as data.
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

struct PlayerSheet {
    // One bit each, in this order
    enum Ability : std::uint32_t {
        walks = 1u << 0,
        jumps = 1u << 1,
        runs = 1u << 2,
        has_pole = 1u << 3,
        strikes = 1u << 4,
        sends_waves = 1u << 5,
        has_special = 1u << 6,
        unknown_7 = 1u << 7,  // nobody asks for it
        flies = 1u << 8,
        dashes = 1u << 9,
        jumps_off_walls = 1u << 10,
        jumps_once_more = 1u << 11,
        looks_down = 1u << 13,
        moves_while_charging = 1u << 14,
        guards = 1u << 15,
        first_blow_is_last = 1u << 16,
        third_blow_is_last = 1u << 17,
        jumps_high = 1u << 18,
        skids = 1u << 19,  // when he turns while he runs
        is_heavy = 1u << 20,
        raises_dust = 1u << 21,
        flaps = 1u << 22,  // jumps in the air again and again, each time a bit lower
        rushes = 1u << 23,
        bounces = 1u << 24,
        dashes_long = 1u << 25,  // as long as the direction is held
        hops = 1u << 26,  // instead of walking
        dashes_in_air = 1u << 27,
    };
    struct Speeds {
        int run_step, brake, run;
        int air_step, air_brake, air;
        int dash_step, dash, dash_begins, dash_time;
        int jump, high_jump, gravity, fall_gravity, fall;
    };
    // Which blows he cries with now and then
    enum class Cries : std::uint8_t { never, when_running, with_light_blows, always };
    struct Voices {
        Cries cries = Cries::never;
        std::vector<int> blow;  // one of them, now and then
        std::vector<int> pain;
        int special = 0;
        int small_wave = 0;
        int large_wave = 0;
        int falls = 0;
    };

    // The light in his hands while he charges
    struct ChargeLightLook {
        int tiles;  // the first one
        int animation;
        std::array<int, 5> cells;  // variants, for so many cells
        int sent;                  // the variant when the wave goes
        Body::Pair beside;         // him, in pixels
        bool ends_when_sent;
        bool own_colours;
        int brightens;  // so many colours change with the fourth cell
    };

    // The light that he sends
    struct SentLook {
        int tiles;               // the first one
        Body::Pair from;         // him, in pixels, for a large one
        Body::Pair flash_from;   // the same for its flash
        std::vector<int> hum;    // of a weaker and of a stronger one, or nothing
    };

    // 0 for an empty name
    static std::uint32_t ability(const std::string& name);

    explicit PlayerSheet(const engine::Json& one);

    std::string name;
    std::uint32_t abilities = 0;
    Area box;
    int defence;
    int power;
    engine::AnimationName figure;
    engine::AnimationName shots;    // and of what he throws; none for some
    Speeds speeds;
    int charge;  // in a step
    int run_pace;            // of his animation, in 1/16
    int charging_walk_pace;  // the same
    std::optional<ChargeLightLook> charge_light;
    SentLook sent;
    int sends_longer;                              // steps
    std::map<int, engine::AnimationName> covers;  // in front of him, for some of his actions
    bool shows_charging;
    bool repeats_charging;     // the animation of it
    bool full_speed_charging;  // the others are half as fast then
    bool counts_jumps;         // among the blows in the air
    bool is_hero;              // answers a blow with his special, and struggles when he burns or freezes
    bool reels_by_place;       // in the air he looks different when he is hit; the others by chance
    bool reels_when_held;
    enum class Pose : std::uint8_t { none, up, down } pose;  // the button that shows it while he stands
    bool is_machine;
    enum class Shell : std::uint8_t { whole, front };
    std::optional<Shell> shell;  // of metal, takes hits for him
    bool is_never_weak;
    Voices voices;
    std::vector<engine::AnimationName> looks;  // for each of his actions
};

struct PlayerSheets {
    explicit PlayerSheets(const engine::Json& table);

    const PlayerSheet& of(int character) const { return all.at(static_cast<std::size_t>(character)); }

    std::vector<PlayerSheet> all;
    std::vector<int> gokus_glow;  // variants of the animation with his colours
    std::vector<int> gokus_early_glow;
    engine::AnimationName early_figure;  // Goku in the first levels
    engine::AnimationName effects;       // the colours of the pictures that carry his blows
    std::vector<engine::AnimationName> pole;
    std::vector<engine::AnimationName> catches;
    std::vector<engine::AnimationName> follow_up_catches;
    std::map<std::string, std::vector<int>> holds;  // from pain to pain, for somebody whom he holds
};

}  // namespace game
