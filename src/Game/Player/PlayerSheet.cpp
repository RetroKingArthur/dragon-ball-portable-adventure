#include "Game/Player/PlayerSheet.hpp"

#include <algorithm>
#include <string_view>

namespace game {
namespace {

using engine::Json;

constexpr std::array<std::string_view, 28> ability_names{
    "walks", "jumps", "runs", "has_pole", "strikes", "sends_waves", "has_special", "unknown_7", "flies", "dashes", "jumps_off_walls", "jumps_once_more", "", "looks_down",
    "moves_while_charging", "guards", "first_blow_is_last", "third_blow_is_last", "jumps_high", "skids", "is_heavy", "raises_dust", "flaps", "rushes", "bounces", "dashes_long", "hops", "dashes_in_air"};

std::vector<int> numbers(const Json& list) {
    std::vector<int> result;
    for (const Json& one : list.list()) result.push_back(one.whole());
    return result;
}

engine::AnimationName name_of(const Json& pair) {
    if (pair.empty()) return {};
    return {static_cast<std::uint16_t>(pair.list().at(0).whole()), static_cast<std::uint8_t>(pair.list().at(1).whole())};
}

std::vector<engine::AnimationName> names_of(const Json& list) {
    std::vector<engine::AnimationName> result;
    for (const Json& one : list.list()) result.push_back(name_of(one));
    return result;
}

std::uint32_t abilities_of(const Json& list) {
    std::uint32_t result = 0;
    for (const Json& one : list.list()) result |= PlayerSheet::ability(one.text());
    return result;
}

Area box_of(const Json& list) {
    const std::vector<int> edges = numbers(list);
    return {edges.at(0), edges.at(1), edges.at(2), edges.at(3)};
}

PlayerSheet::Speeds speeds_of(const Json& one) {
    const auto at = [&](const char* name) { return one[name].whole(); };
    return {.run_step = at("run_step"), .brake = at("brake"), .run = at("run"), .air_step = at("air_step"), .air_brake = at("air_brake"), .air = at("air"),
            .dash_step = at("dash_step"), .dash = at("dash"), .dash_begins = at("dash_begins"), .dash_time = at("dash_time"),
            .jump = at("jump"), .high_jump = at("high_jump"), .gravity = at("gravity"), .fall_gravity = at("fall_gravity"), .fall = at("fall")};
}

PlayerSheet::Voices voices_of(const Json& one) {
    const std::vector<int> waves = numbers(one["wave"]);
    constexpr std::array<std::string_view, 4> cries{"never", "when_running", "with_light_blows", "always"};
    return {.cries = static_cast<PlayerSheet::Cries>(std::ranges::find(cries, one["cries"].text()) - cries.begin()), .blow = numbers(one["blow"]), .pain = numbers(one["pain"]), .special = one["special"].whole(), .small_wave = waves.empty() ? 0 : waves.at(0),
            .large_wave = waves.empty() ? 0 : waves.at(1), .falls = one["falls"].whole()};
}

std::optional<PlayerSheet::ChargeLightLook> light_of(const Json& one) {
    if (one.empty()) return std::nullopt;
    PlayerSheet::ChargeLightLook look{.tiles = one["tiles"].whole(), .animation = one["animation"].whole(), .cells = {}, .sent = one["sent"].whole(),
                                      .beside = {one["beside"].list().at(0).whole(), one["beside"].list().at(1).whole()}, .ends_when_sent = one["ends_when_sent"].yes(),
                                      .own_colours = one["own_colours"].yes(), .brightens = one["brightens"].whole()};
    std::ranges::copy(numbers(one["cells"]), look.cells.begin());
    return look;
}

std::optional<PlayerSheet::Shell> shell_of(const std::string& name) {
    if (name.empty()) return std::nullopt;
    return name == "whole" ? PlayerSheet::Shell::whole : PlayerSheet::Shell::front;
}

PlayerSheet::SentLook sent_of(const Json& one) {
    const auto pair = [&](const char* name) { return Body::Pair{one[name].list().at(0).whole(), one[name].list().at(1).whole()}; };
    return {.tiles = one["tiles"].whole(), .from = pair("from"), .flash_from = pair("flash_from"), .hum = numbers(one["hum"])};
}

std::map<int, engine::AnimationName> covers_of(const Json& list) {
    std::map<int, engine::AnimationName> result;
    for (const Json& one : list.list()) {
        const std::vector<int> cover = numbers(one);
        result[cover.at(0)] = {static_cast<std::uint16_t>(cover.at(1)), static_cast<std::uint8_t>(cover.at(2))};
    }
    return result;
}

}  // namespace

std::uint32_t PlayerSheet::ability(const std::string& name) { return name.empty() ? 0 : 1u << (std::ranges::find(ability_names, name) - ability_names.begin()); }

PlayerSheet::PlayerSheet(const Json& one)
    : name(one["name"].text()),
      abilities(abilities_of(one["can"])),
      box(box_of(one["box"])),
      defence(one["defence"].whole()),
      power(one["power"].whole()),
      figure(name_of(one["figure"])),
      shots(name_of(one["shots"])),
      speeds(speeds_of(one["speeds"])),
      charge(one["charge"].whole()),
      run_pace(one["paces"]["run"].whole()),
      charging_walk_pace(one["paces"]["charging_walk"].whole()),
      charge_light(light_of(one["charge_light"])),
      sent(sent_of(one["sent"])),
      sends_longer(one["sends_longer"].whole()),
      covers(covers_of(one["covers"])),
      shows_charging(one["shows_charging"].yes()),
      repeats_charging(one["repeats_charging"].yes()),
      full_speed_charging(one["full_speed_charging"].yes()),
      counts_jumps(one["counts_jumps"].yes()),
      is_hero(one["is_hero"].yes()),
      reels_by_place(one["reels_by_place"].yes()),
      reels_when_held(one["reels_when_held"].yes()),
      pose(one["pose_with"].text() == "up" ? Pose::up : one["pose_with"].text() == "down" ? Pose::down : Pose::none),
      is_machine(one["shakes_when_hit"].yes()),
      shell(shell_of(one["shell"].text())),
      is_never_weak(one["never_weak"].yes()),
      voices(voices_of(one["voices"])),
      looks(names_of(one["looks"])) {}

PlayerSheets::PlayerSheets(const Json& table)
    : gokus_glow(numbers(table["gokus_glow"]["usual"])),
      gokus_early_glow(numbers(table["gokus_glow"]["early"])),
      early_figure(name_of(table["early_figure"])),
      effects(name_of(table["effects"])),
      pole(names_of(table["pole"])),
      catches(names_of(table["catches"])),
      follow_up_catches(names_of(table["follow_up_catches"])) {
    for (const Json& one : table["characters"].list()) all.emplace_back(one);
    for (const auto& [name, times] : table["holds"].members()) holds[name] = numbers(times);
}

}  // namespace game
