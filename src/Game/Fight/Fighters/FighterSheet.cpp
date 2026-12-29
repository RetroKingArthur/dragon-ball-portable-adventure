#include "Game/Fight/Fighters/FighterSheet.hpp"

#include <string_view>

namespace game {
namespace {

Speeds speeds_of(const engine::Json& one) {
    const auto& list = one.list();
    const auto at = [&](std::size_t i) { return list.at(i).whole(); };
    return {.x = at(0), .y = at(1), .counter = at(2), .change_x = at(3), .change_y = at(4), .most_x = at(5), .least_x = at(6), .most_y = at(7), .least_y = at(8)};
}

FighterSheet::Blows blows_of(const engine::Json& table) {
    FighterSheet::Blows blows;
    for (const std::string_view row : {"forward", "back", "up", "down", "plain"}) {
        std::vector<int>& list = blows.emplace_back();
        for (const engine::Json& one : table[row].list()) list.push_back(one.whole());
    }
    return blows;
}

FighterShape shape_of(const engine::Json& one) {
    const auto& list = one.list();
    return {.left = list.at(0).whole(), .top = list.at(1).whole(), .right = list.at(2).whole(), .bottom = list.at(3).whole()};
}

FighterSheet::Moves moves_of(const engine::Json& table) {
    FighterSheet::Moves moves;
    for (const engine::Json& one : table["first"].list()) moves.first.push_back(static_cast<std::size_t>(one.whole()));
    for (const engine::Json& one : table["frames"].list())
        moves.frames.push_back({.time = one["time"].whole(), .next = one["next"].whole(), .body = shape_of(one["body"]), .blow = shape_of(one["blow"]), .power = one["power"].whole(),
                                .meaning = static_cast<std::uint32_t>(one["meaning"].whole())});
    return moves;
}

}  // namespace

FighterSheet::FighterSheet(const engine::Json& one)
    : jumps_again(one["jumps_again"].yes()),
      hovers(one["hovers"].yes()),
      climbs(one["climbs"].yes()),
      storms(one["storms"].yes()),
      charges(one["charges"].yes()),
      storm_has_own_time(one["storm_has_own_time"].yes()),
      normal(one["normal"].whole()),
      special(one["special"].whole()),
      blows(blows_of(one["blows"])),
      blows_in_air(blows_of(one["blows_in_air"])),
      moves(moves_of(one["moves"])),
      special_moves(moves_of(one["special_moves"])) {
    constexpr std::array<std::string_view, ways> names{"walk_forward", "walk_back", "dash_forward", "dash_back", "jump", "jump_high", "jump_far", "hover", "end_storm"};
    for (std::size_t i = 0; i < ways; ++i) speeds[i] = speeds_of(one["speeds"][names[i]]);
    const engine::Json& glow = one["charge"];
    charge = {glow["begins"].whole(), glow["goes_on"].whole(), glow["effect"].whole(), glow["x"].whole(), glow["y"].whole(), {}};
    for (const engine::Json& sound : glow["sounds"].list()) charge.sounds.push_back(sound.whole());
    const engine::Json& rush = one["storm"];
    storm = {rush["begins"].whole(), rush["goes_on"].whole(), rush["ends"].whole(), rush["steps"].whole()};
    voices.wins_after = one["wins_after"].whole();
    if (charges) {
        const engine::Json& wave = one["waves"];
        waves = {.aims_by_orders = wave["aims_by_orders"].yes(), .glow = wave["glow"].whole(), .glow_steps = wave["glow_steps"].whole(), .family = wave["family"].whole()};
        for (std::size_t i = 0; i < waves.aim.size(); ++i) {
            const engine::Json& aim = wave["aims"].list().at(i);
            waves.aim[i] = {aim["begins"].whole(), aim["fires"].whole(), aim["ends"].whole(), aim["x"].whole(), aim["y"].whole()};
        }
    }
    const engine::Json& cries = one["voices"];
    for (const engine::Json& cry : cries["blows"].list()) voices.blows.push_back(cry.whole());
    if (voices.blows.empty()) return;
    for (std::size_t i = 0; i < voices.waves.size(); ++i) voices.waves[i] = cries["waves"].list().at(i).whole();
    voices.last_blow = cries["last_blow"].whole();
    voices.falls = cries["falls"].whole();
    voices.wins = cries["wins"].whole();
}

FighterSheets::FighterSheets(const engine::Json& table) {
    for (std::size_t i = 0; i < commons; ++i) common[i] = speeds_of(table["common_speeds"].list().at(i));
    for (std::size_t i = 0; i < greats; ++i) great[i] = speeds_of(table["great_attack_speeds"].list().at(i));
    nams_box = shape_of(table["nams_box"]);
    for (const engine::Json& one : table["characters"].list()) sheets.emplace_back(one);
}

}  // namespace game
