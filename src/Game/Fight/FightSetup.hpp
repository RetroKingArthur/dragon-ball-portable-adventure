#pragma once
// Who fights whom, where and by which rules.
#include "Game/Fight/FightData.hpp"
#include "Game/Saving/Save.hpp"

#include <array>

namespace game {

// The numbers are kept in the saved game
enum class FightKind : std::uint8_t {
    versus = 0,
    story = 1,           // to be won; when it is lost the player can try again
    survival = 2,
    story_goal = 3,      // something has to be done in it, and the story goes on in any case
    story_series = 4,    // the next one follows at once, whoever wins
};

constexpr bool is_story(FightKind kind) { return kind == FightKind::story || kind == FightKind::story_goal || kind == FightKind::story_series; }

// What the story waits for in such a fight
enum class StoryGoal : std::uint8_t { none, three_hits, three_guards, hit_after_guard, throw_down };

struct FightSetup {
    struct Contestant {
        int character = 0;
        int look = 0;
        int health = 0;
        int energy = 0;
        int energy_cells = 0;
    };
    FightKind kind = FightKind::versus;
    StoryGoal goal = StoryGoal::none;
    int number = 0;  // in the list of the fights of the story
    int stage = 0;
    int song = 0;
    int seconds = 0;  // -1: without end
    static constexpr int no_computer = 0xff;
    int style = 0;    // of the computer
    bool two_players = false;  // on two machines, see SharedSteps
    int own_side = 0;          // of whoever sits before this machine
    std::array<Contestant, 2> contestants;
};

FightSetup versus_setup(const FightData& data, const Save& save);
// The same with a second player instead of the computer
FightSetup match_setup(const FightData& data, const Save& save, int own_side);
FightSetup story_setup(const FightData& data, const Save& save);

// One after the other, with what is left of health and energy
namespace survival {
constexpr int most_health = 1024;
int first_fight(int difficulty);
bool is_over(int fight, int difficulty);
FightSetup setup(const FightData& data, const Save& save, int health, int energy);
}  // namespace survival

}  // namespace game
