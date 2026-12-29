#include "Game/Saving/StoryPlace.hpp"

#include <algorithm>
#include <bit>

namespace game {

StoryPlace StoryPlace::of(const PlayerState& player, const LevelState& level, const Save& save, int talk) {
    return {
        .what = What::place,
        .levels_done = save.progress.levels,
        .talk = static_cast<std::uint8_t>(talk),
        .character = player.character,
        .points = player.points,
        .level = player.level,
        .level_before = player.level_before,
        .health = player.health,
        .free_charge = player.free_charge,
        .free_charge_time = player.free_charge_time,
        .invincible_time = player.invincible_time,
        .entrance = player.entrance,
        .song = player.song,
        .next_scene = player.next_scene,
        .next_scene_then = player.next_scene_then,
        .has_no_buttons = player.more().has_no_buttons,
        .has_left = player.more().has_left,
        .begun = level.flags.begun,
        .introduced = level.flags.introduced,
        .is_over = level.flags.is_over,
        .is_easier = level.mode.is_easier,
        .no_music = level.mode.no_music,
        .no_effects = level.mode.no_effects,
        .difficulty = level.difficulty,
        .part_of_second = level.part_of_second,
        .seconds = static_cast<std::int16_t>(level.seconds),
        .play_time = save.play_time,
        .items = save.progress.items,
        .characters = save.progress.characters,
        .longest_charge = save.progress.longest_charge,
        .chosen_difficulty = save.difficulty,
        .lives = save.lives,
        .story_level = save.level,
        .story_level2 = save.level2,
        .new_level = save.unlocks.new_level,
        .map_start = save.map_start,
        .health_ups = save.progress.health_ups,
        .charge_ups = save.progress.charge_ups,
        .other_ups = save.progress.other_ups,
        .found = save.unlocks.found,
        .unused = {},
    };
}

void StoryPlace::give_back(PlayerState& player, LevelState& state, Save& save) const {
    player.points = points;
    player.level = level;
    player.level_before = level_before;
    player.health = health;
    player.free_charge = free_charge;
    player.free_charge_time = free_charge_time;
    player.invincible_time = invincible_time;
    player.entrance = entrance;
    player.song = song;
    player.next_scene = next_scene;
    player.next_scene_then = next_scene_then;
    player.character = character;
    player.more().has_no_buttons = has_no_buttons != 0;
    player.more().has_left = has_left != 0;

    state.flags.begun = begun != 0;
    state.flags.introduced = introduced != 0;
    state.flags.is_over = is_over != 0;
    state.mode.is_easier = is_easier != 0;
    state.mode.no_music = no_music != 0;
    state.mode.no_effects = no_effects != 0;
    state.difficulty = difficulty;
    state.part_of_second = part_of_second;
    state.seconds = seconds;

    save.play_time = std::max(save.play_time, play_time);
    save.progress.items = items;
    save.progress.characters = characters;
    save.progress.longest_charge = longest_charge;
    save.difficulty = chosen_difficulty;
    save.lives = lives;
    save.level = story_level;
    save.level2 = story_level2;
    save.unlocks.new_level = new_level;
    save.map_start = map_start;
    save.progress.health_ups = health_ups;
    save.progress.charge_ups = charge_ups;
    save.progress.other_ups = other_ups;
    save.unlocks.found = found;
}

void StoryPlaces::note(int slot, const StoryPlace& place) {
    all_.at(static_cast<std::size_t>(slot)) = place;
    changed_();
}

void StoryPlaces::forget(int slot) {
    StoryPlace& place = all_.at(static_cast<std::size_t>(slot));
    if (place.what == StoryPlace::What::nothing) return;
    place = {};
    changed_();
}

void StoryPlaces::note_chosen(int slot, int levels_done, std::uint8_t difficulty) {
    if (const StoryPlace* const before = find_chosen(slot, levels_done); before != nullptr && before->chosen_difficulty == difficulty) return;
    StoryPlace chosen{};
    chosen.what = StoryPlace::What::chosen;
    chosen.levels_done = static_cast<std::uint8_t>(levels_done);
    chosen.chosen_difficulty = difficulty;
    note(slot, chosen);
}

const StoryPlace* StoryPlaces::find(StoryPlace::What what, int slot, int levels_done) const {
    const StoryPlace& place = all_.at(static_cast<std::size_t>(slot));
    return place.what == what && place.levels_done == levels_done && place.character <= 1 ? &place : nullptr;
}

const StoryPlace* StoryPlaces::find(int slot, int levels_done) const { return find(StoryPlace::What::place, slot, levels_done); }
const StoryPlace* StoryPlaces::find_chosen(int slot, int levels_done) const { return find(StoryPlace::What::chosen, slot, levels_done); }

bool StoryPlaces::empty() const {
    return std::ranges::none_of(all_, [](const StoryPlace& place) { return place.what != StoryPlace::What::nothing; });
}

StoryPlaces::Bytes StoryPlaces::bytes() const { return std::bit_cast<Bytes>(all_); }
void StoryPlaces::take(const Bytes& bytes) { all_ = std::bit_cast<All>(bytes); }

}  // namespace game
