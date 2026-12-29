#include "Game/Menus/InLevel/OpenMenus.hpp"

#include "Game/Menus/Collection/CollectionVisit.hpp"
#include "Game/Menus/InLevel/LevelPauseMenu.hpp"
#include "Game/Parts.hpp"
#include "Game/Player/Acts/Arrival.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"

namespace game {

bool OpenMenus::is_closed() const { return parts_.played.state.flags.shows_nothing || parts_.played.state.flags.nobody_moves; }

void OpenMenus::open_pause() {
    if (is_closed()) return;
    const LevelState::Mode& mode = parts_.level_state().mode;
    const bool from_menu = !mode.story && (mode.catch_korin || mode.rock_crushing || mode.boss_parade || mode.small_fry);
    parts_.screens.start(std::make_unique<LevelPauseMenu>(parts_.tools, pause(), from_menu ? LevelPauseMenu::WayOut::main_menu : LevelPauseMenu::WayOut::map));
    // Nobody else sees these buttons any more
    parts_.now.held = parts_.now.pressed = parts_.now.repeated = 0;
}

void OpenMenus::open_collection() {
    if (!is_closed()) parts_.screens.start(std::make_unique<CollectionVisit>(parts_.tools, pause()));
}

void OpenMenus::begin() { parts_.now.paused = true; }

void OpenMenus::end() {
    parts_.now.paused = false;
    parts_.player_state().held = parts_.now.held & Actions::of_the_original;
}

void OpenMenus::show_status_again() {
    parts_.status.load_colours();
    parts_.status.draw_later();
}

bool OpenMenus::shows_hits() const { return parts_.status.shows_hits(); }

void OpenMenus::leave_to_map() {
    constexpr std::int16_t steps = 20;
    PlayerState& player = parts_.player_state();
    parts_.save().map_start = 0;
    parts_.player.leave(0, true);
    player.next_scene = 0;
    parts_.level_state().begin_again();
    player.timer = steps;
    player.level = -1;
}

void OpenMenus::close_level() {
    parts_.level_state().begin_again();
    parts_.level.close();
}

void OpenMenus::give_away() {
    parts_.level_state().flags.is_put_aside = true;
    parts_.graphics.sprites().set_pause_room(engine::SpriteList::room);
}

void OpenMenus::take_back(int character) {
    LevelState::Flags& flags = parts_.level_state().flags;
    flags.is_put_aside = false;
    flags.lose_pictures = true;
    parts_.status.draw_later();
    parts_.world.pictures().load_what_is_always_there();
    parts_.status.load_sprites();
    parts_.player_state().pressed = 0;
    end();
    if (character != parts_.player_state().character) change_character(character);
}

// Another one was chosen
void OpenMenus::change_character(int before) {
    PlayerState& state = parts_.player_state();
    if (state.more().has_cloud) {
        state.character = static_cast<std::uint8_t>(before);
        return;
    }
    Player& player = parts_.player.player();
    parts_.status.show_new_face();
    take_shape(player);
    player.reset();
    state.more().charges = false;
    state.sprite.palette = 0;
    stop_flicker(parts_.world, state);
    state.charging = state.free_charge;
    player.start(Act::stand);
}

int OpenMenus::character() const { return parts_.played.player.character; }
int OpenMenus::song() const { return parts_.played.player.song; }
bool OpenMenus::has_music() const { return !parts_.played.state.mode.no_music; }
bool OpenMenus::has_effects() const { return !parts_.played.state.mode.no_effects; }

}  // namespace game
