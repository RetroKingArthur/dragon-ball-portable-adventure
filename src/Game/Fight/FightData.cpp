#include "Game/Fight/FightData.hpp"

namespace game {
namespace {

FighterShape shape_of(const engine::Json& edges) {
    const auto& list = edges.list();
    return {list.at(0).whole(), list.at(1).whole(), list.at(2).whole(), list.at(3).whole()};
}

engine::AnimationName animation_of(const engine::Json& one) {
    return {static_cast<std::uint16_t>(one["animation"].whole()), static_cast<std::uint8_t>(one["variant"].whole())};
}

std::vector<FightData::Piece> pieces_of(const engine::Json& list) {
    std::vector<FightData::Piece> pieces;
    for (const engine::Json& one : list.list()) pieces.push_back({animation_of(one), one["x"].whole(), one["y"].whole(), one["room"].whole()});
    return pieces;
}

std::vector<int> numbers_of(const engine::Json& list) {
    std::vector<int> numbers;
    for (const engine::Json& one : list.list()) numbers.push_back(one.whole());
    return numbers;
}

FightData::StoryFight story_fight_of(const engine::Json& one) {
    FightData::StoryFight fight{.contestants = {}, .style = one["style"].whole(), .stage = one["stage"].whole(), .seconds = one["seconds"].whole()};
    for (std::size_t i = 0; i < fight.contestants.size(); ++i) {
        const engine::Json& who = one["contestants"].list().at(i);
        fight.contestants[i] = {who["character"].whole(), who["look"].whole(), who["health"].whole(), who["energy_cells"].whole()};
    }
    return fight;
}

}  // namespace

Shakes::Shakes(const engine::Json& list) {
    for (const engine::Json& shake : list.list()) {
        std::vector<Jump>& jumps = shakes_.emplace_back();
        for (const engine::Json& jump : shake.list()) jumps.push_back({jump.list().at(0).whole(), jump.list().at(1).whole()});
    }
}

Shakes::Jump Shakes::jump(int kind, int left) const {
    const auto& jumps = shakes_.at(static_cast<std::size_t>(kind));
    return left >= 0 && static_cast<std::size_t>(left) < jumps.size() ? jumps[static_cast<std::size_t>(left)] : Jump{};
}

FightData::FightData(const engine::Assets& assets) : shakes(assets.table("fights/shakes")), beams(assets), computer(assets.table("fights/computer")), sheets(assets.table("fights/fighters")) {
    const engine::Json characters = assets.table("fights/characters");
    for (const engine::Json& one : characters.list()) fighters.push_back({shape_of(one["shape"]), shape_of(one["shape_in_air"]), engine::read_colours(one["flash_colours"]), one["hurt_voice"].whole(), one["beaten_voice"].whole()});
    const engine::Json setups = assets.table("fights/setups");
    for (const engine::Json& one : setups["story"].list()) story_fights.push_back(story_fight_of(one));
    for (const engine::Json& one : setups["versus_styles"].list()) versus_styles.push_back(numbers_of(one));
    load_words(assets);
}

void FightData::load_songs(const engine::Json& music) {
    story_songs = numbers_of(music["story_fights"]);
    versus_songs = numbers_of(music["versus"]);
}

void FightData::load_words(const engine::Assets& assets) {
    effects.clear();
    const engine::Json table = assets.table("fights/effects");
    for (const engine::Json& one : table.list())
        effects.push_back({.animation = animation_of(one),
                           .room = one["room"].whole(),
                           .on_screen = one["on_screen"].yes(),
                           .fast = one["fast"].yes()});
    const engine::Json bars = assets.table("fights/bars");
    health_colours = engine::read_colours(bars["health_colours"]);
    name_widths = numbers_of(bars["name_widths"]);
    const engine::Json pause = assets.table("fights/pause");
    pause_menu = pieces_of(pause["menu"]);
    pause_question = pieces_of(pause["question"]);
}

}  // namespace game
