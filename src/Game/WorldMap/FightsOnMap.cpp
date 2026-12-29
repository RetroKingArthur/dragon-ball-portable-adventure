#include "Game/WorldMap/FightsOnMap.hpp"

namespace game {

AfterFight after_story_fight(const Save& save) {
    const auto map_before = [&](int level) { return save.level2 < level ? AfterFight::map : AfterFight::nothing; };
    switch (save.fight.story_fight) {
    case 12:
    case 13:
    case 17:
    case 18: return AfterFight::next_fight;
    case 14: return map_before(6);
    case 15: return map_before(9);
    case 19: return map_before(13);
    default: return AfterFight::nothing;
    }
}

AfterFight after_chosen_fight(const Save& save) {
    switch (save.fight.story_fight) {
    case 21:
    case 22:
    case 26:
    case 27: return AfterFight::next_fight;
    case 23:
    case 24:
    case 28: return AfterFight::map;
    default: return AfterFight::nothing;
    }
}

}  // namespace game
