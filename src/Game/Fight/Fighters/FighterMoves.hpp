#pragma once
// What a fighter does: one behaviour at a time.
#include "Game/Fight/Fighters/Fighter.hpp"
#include "Game/Fight/Rules/BeamReach.hpp"
#include "Game/Fight/Fight.hpp"
#include "Game/Fight/Rules/FightBoxes.hpp"

#include <array>
#include <functional>
#include <memory>

namespace game {

class FighterMoves;

// Behaviours that belong together
class FighterPart {
public:
    explicit FighterPart(FighterMoves& moves) : moves_(moves) {}
    virtual ~FighterPart() = default;
    // False if it is not one of these
    virtual bool start(Fighter& me, int what) = 0;
    virtual bool step(Fighter& me) = 0;

protected:
    FighterMoves& moves_;
};

class GreatAttacks;

class FighterMoves {
public:
    // The fight makes them after the fighters
    struct Surroundings {
        FightBars* const& bars;
        FightEffects* const& effects;
        FightCamera* const& camera;
        FightBoxes* const& boxes;
        FightBeams* const& beams;
        const FightSight& sight;
        // One that goes on without him, longer in each step
        std::function<void(const FightBeams::Beam&)> start_beam;
    };
    FighterMoves(const ScreenTools& tools, const FightData& data, FightMoment& moment, Surroundings around, TwoFighters& two);
    ~FighterMoves();

    void start(Fighter& me, int what);
    void step(Fighter& me);
    bool can_do_great_attack(const Fighter& me) const;

    // What to do after the boxes found something. Nothing happens if they did not.
    void be_struck(Fighter& me);
    void be_struck_from_air(Fighter& me);
    static constexpr std::uint32_t struck = found::ways_to_fall | found::is_hit | found::guard_was_hit | found::is_caught | found::is_caught_second | found::is_caught_third;

    void face_other(Fighter& me) const;
    void face_other_in_air(Fighter& me) const;  // his way stays the same
    static void take_place_of_picture(Fighter& me);  // that has moved away from him
    static void aim_ahead(Fighter& me);
    static void aim_by_orders(Fighter& me);

    // For the behaviours
    const FighterSheet& sheet(const Fighter& me) const { return data_.sheets.of(me.character); }
    const FighterShape& shape(const Fighter& me) const { return data_.fighter(me.character).shape; }
    const FighterShape& shape_in_air(const Fighter& me) const { return data_.fighter(me.character).shape_in_air; }
    const Speeds& speeds(FighterSheets::Common which) const { return data_.sheets.common[which]; }
    const Speeds& great_speeds(FighterSheets::Great which) const { return data_.sheets.great[which]; }
    const FighterShape& nams_box() const { return data_.sheets.nams_box; }
    Fighter& other(const Fighter& me) const { return two_[static_cast<std::size_t>(1 - me.side)]; }
    FightMoment& moment() const { return moment_; }
    FightCamera& camera() const { return *around_.camera; }
    FightBars& bars() const { return *around_.bars; }
    FightBoxes& boxes() const { return *around_.boxes; }
    bool time_is_over() const;
    void sound(int effect) const { tools_.sound.start_effect(effect); }
    bool animate(Fighter& me) const { return tools_.animator.step(me.sprite, me.boxes); }
    void animate_on(Fighter& me) const {  // and begins again at the end
        if (!animate(me)) animate(me);
    }
    void show(Fighter& me, int variant) const { me.show(sheet(me).normal, variant); }
    void show_special(Fighter& me, int variant) const { me.show(sheet(me).special, variant); }

    enum class Turned : std::uint8_t { as_he, as_he_upside_down, against_him, left, right };
    void effect(int kind, const Fighter& me, Turned turned, int x, int y) const;
    void effect_at_feet(int kind, const Fighter& me, Turned turned, int away = 0) const { effect(kind, me, turned, (me.x >> 8) + away, me.y >> 8); }
    void dust_on_both_sides(int kind, const Fighter& me) const;
    void show_lasting(int kind, const Fighter& me, int x, int y) const;

    // For one step. True if it was its last one
    bool add_beam(const FightBeams::Beam& beam) const;
    bool has_room_for_beam() const { return around_.beams->count() < FightBeams::most; }
    bool fire_wave(Fighter& me, int level, int age) const;
    void hit_with(Fighter& me, const std::optional<BeamHit>& hit) const;
    void start_beam(const FightBeams::Beam& beam) const { around_.start_beam(beam); }
    const FightSight& sight() const { return around_.sight; }
    void land(Fighter& me);
    bool do_special(Fighter& me, bool stands_in_air = false);  // a great attack or a wave, if he wants one
    static void steer(Fighter& me);
    static int variant_in_air(const Fighter& me);
    static void clear_row(Fighter& me) { me.row_steps = {}; }

    static constexpr int floor_y = 488 * 256;
    static constexpr int one_level = 256;  // of energy and charge

private:
    const ScreenTools& tools_;
    const FightData& data_;
    FightMoment& moment_;
    Surroundings around_;
    TwoFighters& two_;
    std::array<std::unique_ptr<FighterPart>, 8> parts_;
    const GreatAttacks& great_attacks_;
};

}  // namespace game
