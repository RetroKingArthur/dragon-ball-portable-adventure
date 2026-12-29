#pragma once
// How the game that is played goes on: which kind of game it is, who may move, the clock.
#include <cstdint>

namespace game {

struct LevelState {
    struct Mode {
        bool story : 1;
        bool chosen_level : 1;
        bool unused_2 : 1;
        bool catch_korin : 1;
        bool rock_crushing : 1;
        bool boss_parade : 1;
        bool small_fry : 1;
        bool is_easier : 1;
        bool on_the_clock : 1;  // small fry in a limited time
        bool no_music : 1;
        bool no_effects : 1;
        std::uint8_t unused_11 : 5;
        std::uint16_t unused_16;
    };
    struct Flags {
        bool begun : 1;  // the levels before this one gave the player what he has
        bool most_stop : 1;  // only what belongs to a scene goes on
        bool stop_most : 1;  // from the next step on
        bool everybody_stops : 1;
        bool stop_everybody : 1;  // the same
        bool introduced : 1;
        bool shows_nothing : 1;
        bool is_over : 1;
        bool lose_pictures : 1;  // with the next step
        bool pictures_were_lost : 1;
        bool nobody_moves : 1;
        bool flies : 1;  // the sky moves, and nothing has a ground
        bool is_closed : 1;  // a fight in an arena
        bool has_clock : 1;
        bool loser_goes_back : 1;  // to the level before, and has as many lives as he had
        bool stands_still : 1;     // a level that would move by itself
        bool scene_shifts_camera : 1;
        bool cannot_be_skipped : 1;  // the talk
        bool is_put_aside : 1;  // for what Select has opened
        bool no_lines : 1;  // the front does not wave
        std::uint8_t unused_20 : 4;
        std::uint8_t unused_24;
    };
    std::uint32_t steps;
    Mode mode;
    Flags flags;
    std::int32_t place_mask;  // of all places; not negative in a level that goes round
    std::int16_t shake_x;     // of all sprites, in pixels
    std::int16_t shake_y;
    std::uint8_t difficulty;
    std::uint8_t cue;  // how far the talk is; those who take part wait for it
    std::uint8_t scene_skipped;
    std::uint8_t part_of_second;  // in steps
    std::int32_t seconds;

    // How far the level has gone, in steps
    std::uint32_t age() const { return steps & 0x7fffffff; }
    // For another level
    void begin_again() {
        flags = Flags{.begun = flags.begun};
        shake_x = shake_y = 0;
        place_mask = -1;
        part_of_second = 0;
        seconds = 0;
    }
};
static_assert(sizeof(LevelState::Mode) == 4 && sizeof(LevelState::Flags) == 4 && sizeof(LevelState) == 0x1c);

}  // namespace game
