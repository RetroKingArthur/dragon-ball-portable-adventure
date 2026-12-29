#include "Game/Levels/NewGame.hpp"

#include "Game/Levels/PlacedThings.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {

void begin_game(Surroundings& around, GameKind kind, const Input& input, std::uint32_t seed) {
    constexpr std::uint32_t knows_endless_fight = 0x40000000;  // of what he has found
    constexpr int endless_fight_sound = 905;

    LevelState& level = around.level();
    level.begin_again();
    level.flags = {};
    level.mode = {};
    around.placed_things().go_on();
    around.placed_things().forget_all();

    PlayerState& player = around.player();
    player.next_fight = 0;
    player.next_scene = 0;
    player.points = 0;
    if (kind == GameKind::story) player.level = 0;
    if (kind == GameKind::story || kind == GameKind::chosen_level) player.character = 0;

    level.mode.story = kind == GameKind::story;
    level.mode.chosen_level = kind != GameKind::story;
    level.mode.boss_parade = kind == GameKind::boss_parade;
    level.mode.small_fry = kind == GameKind::small_fry;
    if (kind == GameKind::small_fry) {
        const bool asks_for_it = input.held.has(Action::charge) && input.held.has(Action::guard);
        if (asks_for_it && (around.save().progress.items_stored & knows_endless_fight) != 0)
            around.play(endless_fight_sound);
        else
            level.mode.on_the_clock = true;
    }
    around.tools().random.start(seed);
}

}  // namespace game
