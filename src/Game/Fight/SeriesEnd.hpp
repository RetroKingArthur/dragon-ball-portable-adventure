#pragma once
// After the first fight of a series: the opponent, who was beaten, comes back and fires a wave from behind, and the winner falls.
#include "Game/Fight/Fighters/FighterMoves.hpp"

namespace game {

class SeriesEnd {
public:
    explicit SeriesEnd(FighterMoves& moves) : moves_(moves) {}
    void step_beaten(Fighter& me);
    void step_return(Fighter& me);

private:
    // Both count in Fighter::state. The other one's wave brings `is_hit`
    enum Beaten : std::uint8_t { waits, is_hit, reels, falls, lies };
    enum Return : std::uint8_t { begins, gets_up, vanishes, charges, aims, fires, ends_wave, stands, cheers, jumps = 30 };

    void fall(Fighter& me);
    void start_way(Fighter& me);
    void jump(Fighter& me);
    void vanish(Fighter& me);
    void start_charge(Fighter& me);
    void charge(Fighter& me);
    void fire(Fighter& me);
    void begin_next(Fighter& me);
    static bool has_own_wave(const Fighter& me) { return me.character == mercenary_tao || me.character == piccolo; }

    static constexpr int mercenary_tao = 3;
    static constexpr int piccolo = 6;
    FighterMoves& moves_;
};

}  // namespace game
