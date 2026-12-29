#include "Game/Levels/LevelStepEnd.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {

bool LevelStepEnd::step(const Input&) {
    parts_.settle_hits();
    around_.whole_level().scroll_free_layers();
    ++around_.level().steps;
    turn_flags();

    constexpr int never_paused = 8;
    constexpr std::uint16_t start = 1 << static_cast<unsigned>(Action::pause);
    PlayerState& player = around_.player();
    const bool is_asked = (player.pressed & start) != 0 || parts_.pause_is_wanted();
    if (is_asked && player.health != 0 && !player.more().has_no_buttons && player.level != never_paused && parts_.can_pause()) parts_.pause();
    parts_.draw();
    run_clock();
    ++around_.save().play_time;
    return true;
}

// What was asked for in this step counts in the next one
void LevelStepEnd::turn_flags() {
    LevelState::Flags& flags = around_.level().flags;
    flags.most_stop = flags.stop_most;
    flags.everybody_stops = flags.stop_everybody;
    flags.pictures_were_lost = flags.lose_pictures;
    flags.lose_pictures = false;
}

void LevelStepEnd::run_clock() {
    constexpr int second = 60;
    constexpr int soon_over = 30;
    constexpr int tick = 113;
    LevelState& level = around_.level();
    if (!level.flags.has_clock || level.flags.shows_nothing || level.flags.most_stop || level.flags.everybody_stops || around_.player().more().has_no_buttons) return;
    if (++level.part_of_second < second) return;
    level.part_of_second = 0;
    // How long somebody lasts, or how much is left
    if ((level.mode.boss_parade || level.mode.small_fry) && !level.mode.on_the_clock)
        ++level.seconds;
    else if (level.seconds != 0 && --level.seconds <= soon_over)
        around_.play(tick);
}

}  // namespace game
