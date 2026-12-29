#include "Game/Player/Acts/PlayerScenes.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Outcome/ResultScreen.hpp"
#include "Game/Player/Acts/Arrival.hpp"

#include <utility>

namespace game {
namespace {

enum Look : std::int16_t { stands = 0, flies = 1, falls_down = 10 };

constexpr int no_level = -1;

}  // namespace

void PlayerScenes::begin(Act act) {
    if (act == Act::enter) begin_entering();
    if (act == Act::watch_scene) begin_watching();
}

void PlayerScenes::step(Act act) {
    switch (act) {
        case Act::enter: return enter();
        case Act::watch_scene: return watch();
        case Act::pose: return wait_for_end();
        default: return;
    }
}

// --- He comes

void PlayerScenes::begin_entering() {
    PlayerState& it = me();
    player_.take_up(Act::enter, stands);
    it.flags.no_hits = it.flags.is_still = it.flags.holds_still = true;
    it.more().has_no_buttons = true;
}

void PlayerScenes::enter() {
    constexpr int lasts = 12, krillins_cloud = 4;
    PlayerState& it = me();
    Surroundings& around = player_.around();
    if (it.more().has_cloud && !it.more().rides_cloud) {
        // Only two of them can ride it
        if (it.character > 1 || (it.character == 1 && !Unlocks::has(around.save().unlocks.found, krillins_cloud))) {
            it.character = 0;
            around.show_new_face();
            take_shape(player_);
        }
        player_.make_cloud();
        it.action = flies;
        it.more().rides_cloud = true;
    }
    if (++it.timer <= lasts) return;
    it.flags.no_hits = it.flags.is_still = it.flags.holds_still = false;
    it.contact.ground = true;
    it.more().has_no_buttons = false;
    it.held = around.buttons();
    it.pressed &= key::wave;
    player_.start(Act::stand);
}

void PlayerScenes::call_cloud() {
    me().more().has_cloud = true;
    if (!player_.does(Act::enter)) player_.start(Act::ride_cloud);
}

void PlayerScenes::leave_cloud() {
    player_.reset();
    me().more().has_cloud = me().more().rides_cloud = false;
    if (!player_.does(Act::enter)) player_.start(Act::stand);
}

// --- Others talk

void PlayerScenes::begin_watching() {
    player_.reset();
    player_.take_up(Act::watch_scene, player_.around().level().flags.flies ? flies : stands);
    ThingState::Flags& flags = me().flags;
    flags.dashes = flags.falls = flags.never_falls = false;
}

void PlayerScenes::watch() {
    constexpr std::uint16_t directions = key::directions;
    PlayerState& it = me();
    player_.slow_down();
    if (player_.around().shows_nothing()) return;
    if (it.timer <= 1) {
        ++it.timer;
        return;
    }
    player_.reset();
    it.set_speed(0, 0);
    it.pressed &= key::wave;
    it.held = player_.around().buttons() & static_cast<std::uint16_t>(~directions);
    player_.start(Act::stand);
}

// --- He goes

bool PlayerScenes::turns_into_robot() {
    constexpr int battle_jacket = 10, first = 39, last = 43;
    return me().character == battle_jacket && me().action >= first && me().action <= last;
}

bool PlayerScenes::leave(int entrance, bool at_once) {
    constexpr int waits = 9;
    PlayerState& it = me();
    LevelState& level = player_.around().level();
    const ThingState::Flags& flags = it.flags;
    const bool is_busy = it.more().is_busy || it.more().unused_3 || flags.goes_through || flags.no_hits || flags.hidden || flags.is_still || flags.guards;
    if (is_busy && !at_once) return false;
    if (it.more().leaves_for_good && it.character == 0 && level.mode.story) level.flags.is_over = false;
    int look = turns_into_robot() ? it.action : int{stands};
    player_.reset();
    it.entrance = static_cast<std::int8_t>(entrance);
    if (!it.contact.ground) {
        look = falls_down;
        it.flags.falls = true;
    }
    it.set_speed(0, 0);
    if (level.flags.flies) {
        it.flags.is_still = true;
        look = flies;
    }
    player_.take_up(Act::pose, look);
    it.flags.repeats = it.flags.no_hits = true;
    it.more().has_no_buttons = true;
    it.timer = waits;
    return true;
}

void PlayerScenes::cheer_if_done() {
    constexpr int music = 33;
    constexpr std::int16_t longer = 256;
    if (me().level != no_level) return;
    me().timer = longer;
    if (me().health <= 0) return;
    player_.around().show_sign(StatusSign::clear);
    player_.around().play_music(music);
}

void PlayerScenes::wait_for_end() {
    constexpr int gets_dark = 8, dark = 1, lands = 403;
    constexpr std::int16_t fast = 0x400;
    PlayerState& it = me();
    LevelState& level = player_.around().level();
    if (!turns_into_robot() && !level.flags.flies && it.contact.ground) {
        if (it.action != stands && can(PlayerSheet::is_heavy)) {
            player_.play(lands);
            player_.shake(6);
        }
        it.action = stands;
        it.speed.y = 0;
    }
    --it.timer;
    if (it.timer == gets_dark) {
        if (it.character != 0 || level.mode.chosen_level) {
            it.more().leaves_for_good = false;
            level.flags.is_over = true;
        }
        if (!it.more().leaves_for_good) player_.around().tools().fades.start(engine::ScreenFade::Way::to_black).speed = fast;
    }
    if (it.timer == dark && !it.more().leaves_for_good) level.flags.no_lines = true;
    if (it.timer > 0) return;
    for (const int effects : {1, 2, 3}) player_.around().tools().sound.stop_player(effects);
    it.action = stands;
    it.more().leaves_for_good ? go_on_in_scene() : go();
}

// The level stays, a scene goes on in it
void PlayerScenes::go_on_in_scene() {
    constexpr int needs_new_state = 45, needs_it_too = 63;
    PlayerState& it = me();
    LevelState& level = player_.around().level();
    it.more().leaves_for_good = it.more().has_no_buttons = false;
    level.flags.is_over = false;
    it.held = it.pressed = 0;
    if (it.next_scene == needs_new_state || it.next_scene == needs_it_too) level.begin_again();
    player_.around().begin_scene(std::exchange(it.next_scene, std::uint8_t{0}), std::exchange(it.next_scene_then, std::uint8_t{0}));
    it.flags.is_still = false;
    player_.start(Act::stand);
}

void PlayerScenes::go() {
    me().more().has_left = true;
    player_.around().leave_level();
    player_.around().tools().fades.start(engine::ScreenFade::Way::from_black);
    begin_what_follows();
}

void PlayerScenes::begin_what_follows() {
    constexpr int last_fight = 20;
    PlayerState& it = me();
    Surroundings& around = player_.around();
    LevelState& level = around.level();
    Save& save = around.save();
    Stage& stage = around.tools().stage;
    if (it.next_fight != 0) {
        level.begin_again();
        const int fight = std::exchange(it.next_fight, std::uint8_t{0});
        save.fight.story_fight = static_cast<std::int16_t>(fight);
        return stage.open_story_fight(fight == last_fight ? Destination::ending : Destination::story_map);
    }
    const bool is_last = it.level == no_level;
    if (is_last) {
        it.seconds_left = static_cast<std::int16_t>(level.seconds);
        level.begin_again();
        if (level.mode.boss_parade || level.mode.small_fry) return show_end_of_mode();
    }
    if (save.map_start != 0) save.progress.longest_charge = it.energy;
    if (begin_next_scene()) return;
    if (is_last) return stage.open_map();
    level.flags.is_over = true;
    stage.open_level();
}

void PlayerScenes::show_end_of_mode() {
    using After = ResultScreen::After;
    const ScreenTools& tools = player_.around().tools();
    if (player_.around().save().map_start != 0)
        tools.stage.start(std::make_unique<ResultScreen>(tools, player_.around().level().mode.boss_parade ? After::boss_parade : After::small_fry));
    else
        tools.stage.start(std::make_unique<MainMenu>(tools, 0));
}

bool PlayerScenes::begin_next_scene() {
    PlayerState& it = me();
    LevelState& level = player_.around().level();
    if (it.next_scene == 0 || it.character != 0 || level.mode.chosen_level) return false;
    level.flags.is_over = false;
    player_.around().begin_scene(std::exchange(it.next_scene, std::uint8_t{0}));
    it.next_scene_then = 0;
    return true;
}

}  // namespace game
