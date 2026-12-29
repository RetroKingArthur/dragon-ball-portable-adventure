#pragma once
// Where the player is in the story, for each saved game: the beginning of the part of the level that he plays. The original forgets that when it is switched off.
#include "Game/Levels/LevelState.hpp"
#include "Game/Saving/Save.hpp"
#include "Game/Things/PlayerState.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <span>

namespace game {

// What the level needs to begin as it did. Everything else is made anew, or is in the saved game. These bytes are kept as they are: with another order there has
// to be another version of Game/Saving/SaveFile.
struct StoryPlace {
    enum class What : std::uint8_t {
        nothing,
        place,
        chosen,  // the game was begun in the menu, with its difficulty, but no level yet. Only levels_done and chosen_difficulty count
    };
    What what;
    std::uint8_t levels_done;  // of the saved game to which this belongs
    std::uint8_t talk;         // the level begins with this scene; 0: with the player
    std::uint8_t character;
    // The player
    std::int32_t points;
    std::int16_t level;
    std::int16_t level_before;
    std::int16_t health;
    std::int16_t free_charge;
    std::int16_t free_charge_time;
    std::int16_t invincible_time;
    std::int8_t entrance;
    std::int8_t song;
    std::uint8_t next_scene;
    std::uint8_t next_scene_then;
    std::uint8_t has_no_buttons;
    std::uint8_t has_left;
    // The level
    std::uint8_t begun;
    std::uint8_t introduced;
    std::uint8_t is_over;
    std::uint8_t is_easier;
    std::uint8_t no_music;
    std::uint8_t no_effects;
    std::uint8_t difficulty;
    std::uint8_t part_of_second;
    std::int16_t seconds;
    // The game
    std::uint32_t play_time;
    std::uint32_t items;
    std::uint32_t characters;
    std::int16_t longest_charge;
    std::uint8_t chosen_difficulty;
    std::uint8_t lives;
    std::uint8_t story_level;
    std::uint8_t story_level2;
    std::uint8_t new_level;
    std::uint8_t map_start;
    std::uint8_t health_ups;
    std::uint8_t charge_ups;
    std::uint8_t other_ups;
    Unlocks::Bits found;
    std::array<std::uint8_t, 2> unused;

    // `talk`: see above
    static StoryPlace of(const PlayerState& player, const LevelState& level, const Save& save, int talk);
    void give_back(PlayerState& player, LevelState& level, Save& save) const;
};
static_assert(sizeof(StoryPlace) == 68);

// One for each slot
class StoryPlaces {
public:
    static constexpr int slots = 3;
    using All = std::array<StoryPlace, slots>;
    static constexpr std::size_t size = sizeof(All);
    using Bytes = std::array<std::uint8_t, size>;

    explicit StoryPlaces(std::function<void()> changed) : changed_(std::move(changed)) {}

    void note(int slot, const StoryPlace& place);
    void forget(int slot);
    // A new game was begun in this slot
    void note_chosen(int slot, int levels_done, std::uint8_t difficulty);
    // nullptr when there is none, or when it does not belong to this saved game any more
    const StoryPlace* find(int slot, int levels_done) const;
    // The same for a game that was only begun in the menu
    const StoryPlace* find_chosen(int slot, int levels_done) const;
    bool empty() const;

    Bytes bytes() const;
    void take(const Bytes& bytes);

private:
    const StoryPlace* find(StoryPlace::What what, int slot, int levels_done) const;

    All all_{};
    std::function<void()> changed_;
};

}  // namespace game
