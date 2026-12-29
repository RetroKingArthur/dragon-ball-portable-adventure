#include "Game/Levels/RunningLevel.hpp"

#include "Game/Parts.hpp"
#include "Game/Things/ThingKinds.hpp"

#include <utility>

namespace game {

RunningLevel::LevelAndThings::LevelAndThings(Parts& parts, ThingMaker& maker)
    : level(parts.assets, parts.graphics.display(), parts.graphics.palettes(), parts.motions), things(level, maker) {}

RunningLevel::RunningLevel(Parts& parts) : parts_(parts) { one_.emplace(parts_, maker_); }

void RunningLevel::reset() {
    one_.emplace(parts_, maker_);
    forget();
}

void RunningLevel::forget() {
    parts_.motions.forget();
    things().reset();
    maker_.forget_beaten();
    level().camera_limits().clear();
    level().movement_limits().clear();
}

void RunningLevel::start_game(GameKind kind) {
    begin_game(parts_.world, kind, parts_.input(), parts_.now.pictures_shown);
}

void RunningLevel::note_place() {
    const LevelState& level = parts_.level_state();
    const PlayerState& player = parts_.player_state();
    if (!level.mode.story || level.mode.catch_korin || level.mode.rock_crushing) return;
    const int talk = level.flags.shows_nothing ? player.next_scene : 0;  // it has opened this level, and begins again with it
    parts_.saves.places().note(parts_.save().slot, StoryPlace::of(player, level, parts_.save(), talk));
}

void RunningLevel::go_on_at(const StoryPlace& place) {
    start_game(GameKind::story);
    place.give_back(parts_.player_state(), parts_.level_state(), parts_.save());
    if (place.talk != 0)
        parts_.scenes.start(place.talk);
    else
        begin_from_black();
}

void RunningLevel::begin() {
    note_place();
    LevelState::Flags& flags = parts_.level_state().flags;
    flags.is_closed = flags.flies = flags.is_put_aside = flags.no_lines = false;
    parts_.level_state().cue = 0;
    things().go_on();
    parts_.world.begin_shakes();
    parts_.player.enter_level();
    parts_.contacts.begin();
    constexpr int palettes_in_use = 7;
    constexpr int in_small_fry = 6;
    ThingPictures& pictures = parts_.world.pictures();
    pictures.begin(parts_.level_state().mode.small_fry ? in_small_fry : palettes_in_use);
    pictures.forget_flickers();
    parts_.things.forget_made();
    pictures.load_what_is_always_there();
    parts_.screens.start(std::make_unique<LevelOpening>(level(), things(), player_));
    PlayerState& player = parts_.player_state();
    player.keep_in(parts_.world.space_for(player));
    things().make_in_window();
    parts_.screens.start(std::make_unique<LevelStepEnd>(parts_.world, parts_of_run()));
    parts_.status.create_points();
    flags.begun = true;
}

void RunningLevel::begin_from_black() {
    parts_.fades.start(engine::ScreenFade::Way::from_black);
    begin();
}

void RunningLevel::close() {
    things().close();
    level().free();
}

void RunningLevel::forget_things() {
    things().forget_all();
}

void RunningLevel::draw_later() {
    parts_.graphics.later().add([this] {
        level().draw();
    });
}

LevelStepEnd::Parts RunningLevel::parts_of_run() {
    return {.settle_hits =
                [this] {
                    parts_.contacts.settle();
                },
            .draw = [this] { draw_later(); },
            .can_pause = [this] { return parts_.fades.screen_is_still() && !parts_.now.paused; },
            .pause_is_wanted = [this] { return parts_.now.pause_is_wanted; },
            .pause =
                [this] {
                    parts_.menus.open_pause();
                },
            .end = [this] { parts_.world.pictures().end(); }};
}

bool RunningLevel::Maker::make(const ThingPlace& place) {
    const auto number = static_cast<int>(&place - parts_.level.level().map().things().data());
    return parts_.things.start(make_placed_thing(parts_.world, place), parts_.things.entry_in_level(number)) != ThingName::nobody;
}
bool RunningLevel::Maker::was_found(int find) const { return Unlocks::has(parts_.save().unlocks.found, find); }
void RunningLevel::Maker::forget_beaten() { parts_.played.beaten = {}; }

int RunningLevel::WhoPlays::level() const { return parts_.played.player.level; }
int RunningLevel::WhoPlays::entrance() const { return parts_.played.player.entrance; }
void RunningLevel::WhoPlays::stand_at(Point entrance) {
    PlayerState& player = parts_.player_state();
    const int feet = player.bottom - 8;
    player.place = {entrance.x * 256, (entrance.y - feet) * 256};
}
Point RunningLevel::WhoPlays::place() const {
    const Body::Pair place = parts_.played.player.place;
    return {place.x >> 8, place.y >> 8};
}
void RunningLevel::WhoPlays::show_status() {
    parts_.status.create();
}

}  // namespace game
