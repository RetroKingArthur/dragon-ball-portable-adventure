#include "Game/Player/Acts/Arrival.hpp"

#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Saving/Save.hpp"
#include "Game/Enemies/RedRibbon/MetalShell.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

constexpr int most_cells = 4;
constexpr int most_health = 0x400;
constexpr int tournament = 8;  // the level that goes on with what he had in the one before (a guess)

void take_what_was_found(PlayerState& it, const Progress& progress) {
    constexpr int usual_health = 512, more_health = 128, most_ups = 4;
    it.most_health = in_16_bits(std::min(progress.health_ups * more_health + usual_health, most_health));
    it.cells = static_cast<std::int8_t>(std::min(progress.charge_ups + 1, most_cells));
    it.strike_ups = static_cast<std::uint8_t>(std::min<int>(progress.other_ups, most_ups));
}
void take_energy(PlayerState& it, int energy) { it.energy = in_16_bits(std::min(energy, it.cells * PlayerState::cell)); }
void need_a_cell(PlayerState& it) { it.energy = std::max(it.energy, in_16_bits(PlayerState::cell)); }

void have_everything(PlayerState& it) {
    it.strike_ups = it.cells = most_cells;
    it.energy = most_cells * PlayerState::cell;
    it.health = it.most_health = most_health;
}
void forget_gifts(PlayerState& it) { it.free_charge = it.free_charge_time = it.invincible_time = 0; }
void forget_buttons(PlayerState& it) { it.held = it.pressed = it.released = it.repeated = 0; }

// The first level since the map, or since the mode was chosen
void begin_game(Surroundings& around, PlayerState& it) {
    LevelState& level = around.level();
    Save& save = around.save();
    level.difficulty = save.difficulty;
    if (level.difficulty != 0)
        --level.difficulty;
    else
        level.mode.is_easier = true;
    it.next_scene_then = it.exit = 0;
    save.lives = std::max(save.lives, std::uint8_t{2});
    take_what_was_found(it, save.progress);
    take_energy(it, std::max<int>(save.progress.longest_charge, PlayerState::cell));
    it.health = it.most_health;
    if (level.mode.boss_parade) {
        constexpr int first = 5, scene = 27;
        level.mode.is_easier = false;
        level.flags.is_over = true;
        it.next_scene = scene;
        it.level = first;
        have_everything(it);
    }
    if (level.mode.small_fry) {
        constexpr int first = 168, time = 150, less_energy = 2 * PlayerState::cell;
        level.mode.is_easier = false;
        level.flags.is_over = true;
        it.level = first;
        have_everything(it);
        if (level.mode.on_the_clock) {
            it.energy = less_energy;
            level.seconds = time;
        }
    }
    it.song = 0;
    it.points = 0;
    it.entrance = 0;
    forget_gifts(it);
    it.unknown_dd = 0;
    forget_buttons(it);
}

void go_on_with_game(Surroundings& around, PlayerState& it) {
    const Progress& progress = around.save().progress;
    take_what_was_found(it, progress);
    take_energy(it, progress.longest_charge);
    if (it.health > 0 && around.level().flags.introduced) return;
    if (it.health <= 0) {
        it.health = it.most_health;
        need_a_cell(it);
    }
    forget_gifts(it);
}

void forget_last_level(PlayerState& it) {
    it.action = 0;
    it.charging = it.stun = 0;
    it.unknown_cc = 0;
    it.stops_for = 0;
    it.kept = 0;
    it.repeat_time = 0;
    it.held_by = it.opponent = ThingName::nobody;
    it.safe_time = 0;
    it.wall_jump_time = 0;
    it.wall_jump_button = 0;
    it.camera_goal = it.camera_shift = it.moved_by = {};
    it.pushed = 0;
    it.shake_time = it.shake_time_2 = 0;
    it.seconds_left = 0;
    it.hit_height = it.cloud_feet = it.cloud_height = 0;
    it.blows_on_ground = it.blows_in_air = 0;
    it.cloud_speed = it.cloud_dip = 0;
    it.abilities = 0;
    it.air_time = 0;
    it.charged_cells = it.steps_in_act = it.dash_window = it.crushed_time = 0;
}

// His own colours, and the lighter ones that he flickers with
void load_glow(ThingPictures& pictures, const PlayerSheets& sheets, const PlayerSheet& sheet, engine::AnimationName figure, bool is_early) {
    static constexpr std::array<ThingPictures::Tint, 9> tints{{
        {}, {31, 31, 8, 32}, {31, 31, 8, 64}, {31, 31, 8, 128}, {30, 16, 4, 32}, {30, 16, 4, 128}, {31, 31, 31, 24}, {31, 31, 31, 48}, {31, 31, 31, 96}}};
    constexpr int own = 0;
    constexpr std::uint16_t gokus = 2;
    const std::vector<int>& glow = is_early ? sheets.gokus_early_glow : sheets.gokus_glow;
    for (std::size_t i = 0; i < tints.size(); ++i) {
        if (sheet.is_hero && i != 0) {
            pictures.load_colours({gokus, static_cast<std::uint8_t>(glow.at(i - 1))}, own);
        } else {
            pictures.load_colours(sheet.is_hero ? figure : engine::AnimationName{figure.number, 0}, own);
            if (!sheet.is_hero) pictures.tint_colours(own, tints.at(i));
        }
        pictures.keep_colours(own, static_cast<int>(i));
    }
    pictures.load_colours(figure, own);
}

// Goku learns some things only later in the story
std::uint32_t abilities_of(const PlayerSheet& sheet, int character, Surroundings& around) {
    constexpr int pole = 10, learns_waves_after = 3;
    std::uint32_t abilities = sheet.abilities;
    if (character != 0) return abilities;
    const Save& save = around.save();
    if (!Unlocks::has(save.unlocks.found, pole)) abilities &= ~PlayerSheet::has_pole;
    if (around.level().mode.story && save.progress.levels <= learns_waves_after) abilities &= ~(PlayerSheet::sends_waves | PlayerSheet::moves_while_charging);
    return abilities;
}

void give_shell(Player& player) {
    if (!player.sheet().shell) return;
    Surroundings& around = player.around();
    const auto kind = *player.sheet().shell == PlayerSheet::Shell::whole ? MetalShell::Kind::whole : MetalShell::Kind::front;
    const ThingState* const shell = around.make(std::make_unique<MetalShell>(around, player.it(), kind));
    player.it().shield = shell == nullptr ? ThingName::nobody : around.name_of(*shell);
}

}  // namespace

void take_shape(Player& player) {
    constexpr int changes_clothes_after = 6;
    constexpr int effects = 1, shots = 2;  // palettes
    PlayerState& it = player.it();
    Surroundings& around = player.around();
    ThingPictures& pictures = around.pictures();
    const int bottom = it.bottom;
    it.more().is_machine = it.more().is_never_weak = false;
    it.gravity = in_16_bits(player.sheet().speeds.gravity);
    it.fastest_fall = in_16_bits(player.sheet().speeds.fall);
    it.shield = ThingName::nobody;
    it.shots = 0;
    if ((around.save().progress.characters & 1u << it.character) == 0) it.character = 0;

    const PlayerSheets& sheets = player.sheets();
    const PlayerSheet& sheet = player.sheet();
    const bool is_early = it.character == 0 && around.level().mode.story && around.save().progress.levels <= changes_clothes_after;
    it.abilities = abilities_of(sheet, it.character, around);
    it.set_box(sheet.box);
    load_glow(pictures, sheets, sheet, is_early ? sheets.early_figure : sheet.figure, is_early);
    if (sheet.shots.number != 0) pictures.load_colours(sheet.shots, shots);
    if (it.character == 0) {
        begin_pole(around, it, sheets);
        begin_grip(around, it, sheets, GripKind::follow_up);
    }
    it.defence = static_cast<std::int8_t>(sheet.defence);
    it.power = static_cast<std::int8_t>(sheet.power);
    if (sheet.is_machine) it.more().is_machine = true;
    if (sheet.is_never_weak) it.more().is_never_weak = true;
    give_shell(player);
    if (!sheet.covers.empty()) begin_cover(around, it, sheets);
    pictures.load_colours(sheets.effects, effects);
    it.place.y -= (it.bottom - bottom) * 256;
}

void arrive(Player& player) {
    constexpr int in_order = 10;
    constexpr engine::AnimationName first_picture{4, 0};
    constexpr int bottom_before = 8;
    PlayerState& it = player.it();
    Surroundings& around = player.around();
    LevelState& level = around.level();
    if (it.level == tournament) level.flags.introduced = true;

    const bool had_no_buttons = level.flags.begun && it.more().has_no_buttons;
    const bool has_left = it.more().has_left;
    Thing::clear(it);
    it.keep_in(around.space_for(it));
    it.shield = ThingName::nobody;
    it.more().has_no_buttons = had_no_buttons;
    it.more().has_left = has_left;
    player.set_doing({});

    it.flags.strikes = true;
    player.be_touchable();
    it.does[ThingState::strike_box] = 0x13;
    it.nothing_from[ThingState::strike_box] = 0x1fdff;
    it.place = {0x3000, 0x8000};
    if (it.character != 0 || level.mode.chosen_level) level.flags.is_over = true;
    level.flags.begun ? go_on_with_game(around, it) : begin_game(around, it);
    forget_last_level(it);
    player.reset();

    ThingSprite::Flags how{};
    how.priority = 2;
    how.keeps_colours = true;
    it.sprite.set_up(ThingSprite::first_tile, in_order, first_picture, 0, how);
    it.bottom = bottom_before;
    take_shape(player);
    it.sprite.show(player.sheet().looks.front());
    it.contact.ground = true;

    const bool is_first = !level.flags.introduced;
    if (is_first) need_a_cell(it);
    if (is_first || it.level == tournament) {
        level.part_of_second = 0;
        it.health = it.most_health;
        it.level_before = it.level;
    }
    if (is_first) forget_buttons(it);
    player.start(is_first ? Act::enter : Act::stand);
}

}  // namespace game
