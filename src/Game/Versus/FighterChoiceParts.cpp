#include "Game/Versus/FighterChoiceParts.hpp"

namespace game {

std::size_t move_among(const FighterList& list, engine::sound::SoundMachine& sound, std::size_t fighter, const Actions& buttons, std::size_t side) {
    using enum FighterList::Direction;
    const auto move = [&](Action one, FighterList::Direction one_way, Action other, FighterList::Direction other_way) {
        if (!buttons.has(one) && !buttons.has(other)) return;
        sound.start(menu_sound::move);
        if (buttons.has(one)) fighter = list.next(fighter, one_way, side);
        if (buttons.has(other)) fighter = list.next(fighter, other_way, side);
    };
    move(Action::up, up, Action::down, down);
    move(Action::left, left, Action::right, right);
    return fighter;
}

int palette_beside(const FighterLook& left) {
    constexpr int stage_palette = 10;
    constexpr int other_stage_palette = 9;
    return left.figure.palette == stage_palette ? other_stage_palette : stage_palette;
}

void keep_choice(FightChoice& fight, const FighterLooks& looks, const std::array<Contestant, 2>& contestants, const FightRules& rules) {
    constexpr int health_of_mark = 256;
    for (std::size_t i = 0; i < contestants.size(); ++i) {
        const Contestant& contestant = contestants[i];
        fight.fighters[i] = static_cast<std::uint8_t>(looks[contestant.fighter].number);
        fight.colours[i] = contestant.other_colours ? 1 : 0;
        fight.health[i] = static_cast<std::int16_t>(contestant.health * health_of_mark);
    }
    fight.stage = static_cast<std::uint8_t>(rules.stage);
    fight.time = static_cast<std::uint8_t>(rules.seconds());
}

}  // namespace game
