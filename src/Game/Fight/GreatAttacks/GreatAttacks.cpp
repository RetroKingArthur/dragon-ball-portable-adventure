#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"

#include "Game/Fight/Pilots/Orders.hpp"

namespace game {

void GreatAttack::announce(Fighter& me, int steps) const {
    constexpr int begins = 305;
    keep_dark(me);
    moves_.sound(begins);
    me.energy = 0;
    moves_.moment().pause = steps;
}

void GreatAttack::keep_dark(Fighter& me) const {
    me.moves_when_still = true;
    moves_.moment().flashes_dark = true;
    me.sprite.kind = engine::Sprite::Kind::see_through;
}

bool LoneBeam::step(const Input&) {
    if (moves_.add_beam(beam_)) return false;
    if (!moves_.moment().stands_still) beam_.age += 2;
    return true;
}

GreatAttacks::GreatAttacks(FighterMoves& moves) : FighterPart(moves) {
    constexpr int goku = 0;
    constexpr int jackie_chun = 1;
    constexpr int tien = 2;
    constexpr int piccolo = 6;
    constexpr int nam = 9;
    all_[goku] = std::make_unique<GokusAttack>(moves);
    all_[jackie_chun] = std::make_unique<JackiesAttack>(moves);
    all_[tien] = std::make_unique<TiensAttack>(moves);
    all_[piccolo] = std::make_unique<PiccolosAttack>(moves);
    all_[nam] = std::make_unique<NamsAttack>(moves);
}

bool GreatAttacks::can(const Fighter& me) const {
    const auto mine = all_.find(me.character);
    return mine != all_.end() && me.wants(order::great_attack) && mine->second->can(me);
}

bool GreatAttacks::start(Fighter& me, int what) {
    if (what != act::do_great_attack) return false;
    me.state = what;
    me.part = 0;
    all_.at(me.character)->start(me);
    return true;
}

bool GreatAttacks::step(Fighter& me) {
    if (me.state != act::do_great_attack) return false;
    all_.at(me.character)->step(me);
    return true;
}

}  // namespace game
