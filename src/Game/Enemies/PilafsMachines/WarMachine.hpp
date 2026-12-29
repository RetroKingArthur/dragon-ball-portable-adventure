#pragma once
// Pilaf's machines: what they do before they fight and when they break, and the dust under those that hover.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Pictures/Puff.hpp"

namespace game {

class WarMachine : public Boss {
public:
    using Boss::Boss;

protected:
    virtual const char* colours_of_fury() const { return ""; }
    // While it is furious its next attack shows it and cannot be stopped
    void show_anger();
    void calm_down_again();

    virtual bool is_strong() { return it().level != 0 || is_weakened(); }
    // Some come as two: whether the other one is beaten already
    bool is_alone() { return static_cast<std::int16_t>(around_.beaten()[0]) != 0; }

    void wait_for_talk();
    // Goes out of the picture when the talk is over
    template <class Kind>
    void begin_in_talk(void (Kind::*what)()) {
        start(what, 0);
        it().flags.repeats = true;
        it().set_speed(0, 0);
    }
    void leave_after_talk(const char* path);

    // Where its pieces come out, in pixels below its middle
    struct Height {
        int lowest = 31;
        int range = 64;  // a power of two
    };
    // `first`: of its three last steps
    void begin_to_break(int first, Height pieces);
    void begin_to_break(int first) { begin_to_break(first, Height{31, 64}); }
    void break_down();
    virtual void lie_broken() {}
    void throw_pieces(int count);

    void dust_on_both_sides(Puff::From from);
    // Once in each step, with the number of it
    void stir_ground(int step, int feet = 14);

private:
    int first_broken_step_ = 0;
    Height pieces_{31, 64};
};

}  // namespace game
