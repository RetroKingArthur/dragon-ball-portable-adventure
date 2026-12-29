#include "Game/Fight/FightSetup.hpp"

namespace game {
namespace {

constexpr int full_energy = 256;  // for one great attack
constexpr int most_cells = 4;
constexpr int fights_of_story = 44;

FightSetup from_list(const FightData& data, int number) {
    const FightData::StoryFight& fight = data.story_fights.at(static_cast<std::size_t>(number));
    FightSetup setup{.number = number, .stage = fight.stage, .song = data.story_songs.at(static_cast<std::size_t>(number)), .seconds = fight.seconds, .style = fight.style};
    for (std::size_t i = 0; i < setup.contestants.size(); ++i) {
        const FightData::StoryFight::Contestant& one = fight.contestants[i];
        setup.contestants[i] = {.character = one.character, .look = one.look, .health = one.health, .energy = full_energy, .energy_cells = one.energy_cells};
    }
    return setup;
}

}  // namespace

FightSetup versus_setup(const FightData& data, const Save& save) {
    const FightChoice& choice = save.fight;
    FightSetup setup{.kind = FightKind::versus,
                     .stage = choice.stage,
                     .song = data.versus_songs.at(choice.stage),
                     .seconds = static_cast<std::int8_t>(choice.time),
                     .style = data.versus_styles.at(save.difficulty).at(choice.fighters[1])};
    for (std::size_t i = 0; i < setup.contestants.size(); ++i)
        setup.contestants[i] = {.character = choice.fighters[i], .look = choice.colours[i], .health = choice.health[i], .energy = full_energy, .energy_cells = most_cells};
    return setup;
}

FightSetup match_setup(const FightData& data, const Save& save, int own_side) {
    FightSetup setup = versus_setup(data, save);
    setup.style = FightSetup::no_computer;
    setup.two_players = true;
    setup.own_side = own_side;
    return setup;
}

FightSetup story_setup(const FightData& data, const Save& save) {
    const int fight = save.fight.story_fight;
    FightSetup setup = from_list(data, fight + save.difficulty * fights_of_story);
    setup.kind = FightKind::story;
    switch (fight) {
        case 0: setup.goal = StoryGoal::three_hits; break;
        case 41: setup.goal = StoryGoal::three_guards; break;
        case 42: setup.goal = StoryGoal::hit_after_guard; break;
        case 43: setup.goal = StoryGoal::throw_down; break;
        case 4:
        case 10: setup.kind = FightKind::story_series; break;
        default: break;
    }
    if (setup.goal != StoryGoal::none) setup.kind = FightKind::story_goal;
    return setup;
}

namespace survival {

int first_fight(int difficulty) { return difficulty * fights_of_story + 30; }
bool is_over(int fight, int difficulty) { return fight >= difficulty * fights_of_story + 41; }

FightSetup setup(const FightData& data, const Save& save, int health, int energy) {
    FightSetup setup = from_list(data, save.fight.story_fight);
    setup.kind = FightKind::survival;
    setup.contestants[0] = {.character = save.fight.fighters[0], .look = save.fight.colours[0], .health = health, .energy = energy, .energy_cells = most_cells};
    return setup;
}

}  // namespace survival
}  // namespace game
