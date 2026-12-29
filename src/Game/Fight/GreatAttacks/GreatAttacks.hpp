#pragma once
// The great attacks. Five of the characters have one, each works in its own way.
#include "Game/Fight/Fighters/FighterMoves.hpp"

#include <map>

namespace game {

class GreatAttack {
public:
    explicit GreatAttack(FighterMoves& moves) : moves_(moves) {}
    virtual ~GreatAttack() = default;
    virtual bool can(const Fighter& me) const = 0;
    virtual void start(Fighter& me) = 0;
    virtual void step(Fighter& me) = 0;

protected:
    static bool has_energy(const Fighter& me) { return me.energy >= 4 * FighterMoves::one_level; }
    // The fight stands still and gets dark
    void announce(Fighter& me, int steps) const;
    void keep_dark(Fighter& me) const;
    void go_on_after(Fighter& me, int what) const {  // the animation
        if (moves_.animate(me)) return;
        moves_.start(me, what);
        moves_.animate(me);
    }
    FighterMoves& moves_;
};

// A beam that goes on by itself and gets longer
class LoneBeam final : public Screen {
public:
    LoneBeam(const FighterMoves& moves, const FightBeams::Beam& beam) : moves_(moves), beam_(beam) {}
    bool step(const Input& input) override;

private:
    const FighterMoves& moves_;
    FightBeams::Beam beam_;
};

class GreatAttacks final : public FighterPart {
public:
    explicit GreatAttacks(FighterMoves& moves);
    bool can(const Fighter& me) const;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    std::map<int, std::unique_ptr<GreatAttack>> all_;  // by character
};

// Dives through the other one with a beam behind him
class GokusAttack final : public GreatAttack {
public:
    using GreatAttack::GreatAttack;
    bool can(const Fighter& me) const override { return has_energy(me) && me.in_air; }
    void start(Fighter& me) override;
    void step(Fighter& me) override;

private:
    enum Part : std::uint8_t { gathers, waits, dives };
    void gather(Fighter& me);
    void wait(Fighter& me);
    void start_dive(Fighter& me);
    int angle_to_other(const Fighter& me) const;
    static void fly(Fighter& me);
    void dive(Fighter& me);
};

// Gets lightning onto the other one and holds him with it
class JackiesAttack final : public GreatAttack {
public:
    using GreatAttack::GreatAttack;
    bool can(const Fighter& me) const override { return has_energy(me) && !me.in_air; }
    void start(Fighter& me) override;
    void step(Fighter& me) override;

private:
    enum Part : std::uint8_t { gathers, waits, reaches, holds, drains, misses, ends };
    void gather(Fighter& me);
    void wait(Fighter& me);
    void reach(Fighter& me);
    void hold(Fighter& me);
    void drain(Fighter& me);
    void start_end(Fighter& me, Part part);
    static FightCamera::Place hand(const Fighter& me) { return {4 * me.direction(), -12}; }
    // True if it was the last step of this beam
    bool lighten(const Fighter& me, int beam, int age) const {
        return moves_.add_beam({.kind = beam, .age = age, .angle = me.angle, .from = hand(me), .side = me.side});
    }
    void show_glow(int kind, const Fighter& me) const { moves_.show_lasting(kind, me, me.x >> 8, me.y >> 8); }
};

// Rises out of the picture and sends a light from above
class TiensAttack final : public GreatAttack {
public:
    using GreatAttack::GreatAttack;
    bool can(const Fighter& me) const override { return has_energy(me); }
    void start(Fighter& me) override;
    void step(Fighter& me) override;

private:
    enum Part : std::uint8_t { rises, stops, waits, shines, has_hit, ends };
    void start_stop(Fighter& me);
    void rise(Fighter& me);
    void wait(Fighter& me);
    void shine(Fighter& me);
    void shine_on(Fighter& me);
    void start_end(Fighter& me);
    void light(const Fighter& me, int age) const;
};

// A beam that reaches the other one at once
class PiccolosAttack final : public GreatAttack {
public:
    using GreatAttack::GreatAttack;
    bool can(const Fighter& me) const override { return has_energy(me) && !me.in_air; }
    void start(Fighter& me) override;
    void step(Fighter& me) override;

private:
    enum Part : std::uint8_t { gathers, waits, fires, ends };
    void gather(Fighter& me);
    void wait(Fighter& me);
    void fire(Fighter& me);
};

// Jumps high and falls onto the other one. It costs nothing
class NamsAttack final : public GreatAttack {
public:
    using GreatAttack::GreatAttack;
    bool can(const Fighter& me) const override { return !me.in_air; }
    void start(Fighter& me) override;
    void step(Fighter& me) override;

private:
    enum Part : std::uint8_t { rises, falls, carries, bounces };
    void rise(Fighter& me);
    void fall(Fighter& me);
    void carry(Fighter& me);
    void crash(Fighter& me);
    void bounce(Fighter& me);
    void start_bounce(Fighter& me);
    void animate_anew(Fighter& me) const;
};

}  // namespace game
