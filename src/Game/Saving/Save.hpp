#pragma once
// Everything about a saved game that the game needs while it runs.
#include <array>
#include <cstdint>

namespace game {

// The things that can be found or earned: the pages of the collection, each with its number. What is found in a level counts at once, but is only
// kept (`stored`) when the level has been finished.
struct Unlocks {
    static constexpr int count = 54;
    static constexpr int complete = 54;  // stands for all the others
    static constexpr int bytes = 7;
    using Bits = std::array<std::uint8_t, bytes>;

    std::uint8_t menu;  // bits for items of the main menu; the lowest three: the story was finished once
    Bits stored;
    Bits found;
    std::uint8_t unknown_f;
    std::uint8_t new_level;  // the world map shows this level as a new one, 255: none (a guess)
    std::uint8_t unknown_11[3];

    static bool has(const Bits& bits, int number) {
        const auto place = static_cast<std::uint8_t>(number);
        return (bits[place / 8] >> place % 8 & 1) != 0;
    }
    static void set(Bits& bits, int number) { bits[static_cast<std::uint8_t>(number) / 8] |= static_cast<std::uint8_t>(1 << number % 8); }

    // Also brings `complete` up to date
    int missing();
};

// How far the story is
struct Progress {
    std::uint8_t levels;  // reached: up to 17 the first story, from 18 on the second one, 35: all
    std::uint8_t unknown_1;
    std::int16_t longest_charge;
    std::uint32_t items_stored;  // found in the levels, one bit each
    std::uint32_t items;
    std::uint32_t characters;  // who can be chosen (a guess)
    std::uint8_t unknown_10[4];
    std::uint8_t health_ups;
    std::uint8_t charge_ups;
    std::uint8_t other_ups;
    std::uint8_t unknown_17;
};

// What was chosen for the next fight
struct FightChoice {
    std::uint8_t mode;
    std::uint8_t unknown_1;
    std::uint16_t kind;
    std::int16_t story_fight;
    std::uint8_t fighters[2];
    std::uint8_t colours[2];
    std::int16_t health[2];
    std::uint8_t unknown_e[2];
    std::uint8_t stage;
    std::uint8_t time;  // seconds, 255: no end
    std::uint8_t unknown_12[4];
    std::uint8_t ended;
    std::uint8_t style;  // of the computer
    std::uint8_t options[3];  // for two consoles: which fighters each player can choose, and whether the stages are there
    std::uint8_t unknown_1b;
};

// The three best results of two small games
struct Records {
    static constexpr int most_first = 99;
    static constexpr int most_second = 9999;

    std::array<std::uint8_t, 3> first;
    std::uint8_t unknown_3;
    std::array<std::uint16_t, 3> second;
    std::uint8_t unknown_a[2];
};

// Order and sizes are the original's: some of it is written into saved games as it is, all of it has its order
struct Save {
    static constexpr std::uint32_t mark_value = 0x9547424c;
    static constexpr int last_of_first_story = 17;
    static constexpr int all_levels = 35;

    std::uint16_t story_state;  // 0: never finished, 1: finished, 2: with everything found
    std::uint8_t settings;      // bit 0: the sound test is there; when written, the slot is in the upper half
    std::uint8_t slot;
    std::uint8_t level;   // up to 17: of the first story, 18: `level2` counts
    std::uint8_t level2;  // of the second story
    std::uint8_t lives;
    std::uint8_t difficulty;
    std::uint8_t language;  // 2 to 6
    std::uint8_t unknown_9[3];
    std::int32_t unknown_c;
    std::uint32_t play_time;   // in steps
    std::uint32_t title_time;  // steps since the title was there
    std::uint32_t mark;
    std::uint8_t write_count;
    std::uint8_t map_reason;  // why the world map is opened
    std::int8_t unknown_1e;
    std::uint8_t map_start;
    std::uint8_t unknown_20[2];
    std::uint8_t clock_runs;
    std::uint8_t lesson_fight;  // the fight between the lessons that begins again after it was lost
    Unlocks unlocks;
    Progress progress;
    FightChoice fight;
    Records records;
    std::uint8_t unknown_78[32];

    bool operator==(const Save& other) const;

    // How often the story was finished: a value for story_state
    std::uint16_t finished() const;
    // Things that count as found in `from` give this one its characters and longer bars
    void use_unlocks_of(const Save& from);
    // What was found since is dropped, or kept
    void forget_found();
    void keep_found();
    void store(int unlock);
    void find(int unlock);
    // The figure of a character: he can be chosen at once
    void find_character(int number);
    // One of those who fight in the tournaments
    void find_fighter();
    // The story has been played to its end. True when that is new and somebody has to be told.
    bool finish_story();         // Goku's
    bool finish_second_story();  // Krillin's
    // Values that cannot be are put right
    void limit();
};
static_assert(sizeof(Unlocks) == 0x14 && sizeof(Progress) == 0x18 && sizeof(FightChoice) == 0x1c && sizeof(Records) == 0xc && sizeof(Save) == 0x98);

}  // namespace game
