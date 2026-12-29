#pragma once
// Nobody sees them: they let enemies come, one after another.
#include "Game/Things/PlacedThing.hpp"

#include <array>

namespace game {

class Maker : public PlacedThing {
public:
    using PlacedThing::PlacedThing;

protected:
    // From where the new one comes, just outside of the screen
    enum class Side : std::uint8_t { its_place, right, left, left_or_right, top };
    void be_there_unseen();
    // How far that is from its place, in pixels
    Body::Pair way_from(Side side);
    void keep(PlacedState* made);
    // Forgets those that have gone. `what` is called with each of them.
    template <class What>
    void forget_gone(What what) {
        for (PlacedState*& one : made_)
            if (one != nullptr && one->flags.gone) {
                what(*one);
                one = nullptr;
            }
    }
    bool has_some() const;
    // Those that went without being beaten can come again
    bool comes_again(const PlacedState& thing) const { return (place().flags & repeats_unbeaten) != 0 && thing.health > 0; }
    // Groups and the like that its enemies get from it
    std::uint32_t inherited_flags() const { return (place().flags & 0x1e000000) >> 24; }

    std::uint8_t& there_now() { return it().path_step; }
    std::uint8_t& came() { return it().path_time; }
    std::int16_t& beaten() { return it().count; }

private:
    static constexpr std::uint32_t repeats_unbeaten = 0x1c000000;
    std::array<PlacedState*, 5> made_{};
};

// All of one kind, as many as the list of the level says
class EnemyMaker final : public Maker {
public:
    using Maker::Maker;
    bool enter() override;

private:
    enum Flag : std::uint32_t { gives_area = 0x1000000, only_while_closed = 0x20000000 };
    int delay() const { return place().extra[0] * 2; }
    int total() const { return place().extra[1]; }
    int at_once() const { return place().extra[2] == 0 ? 1 : place().extra[2]; }
    bool is_time();
    bool somebody_is_near();
    void wait();
    void make();
    void count();
};

// The enemies of the small game with small fry: a long list of them
class WaveMaker final : public Maker {
public:
    using Maker::Maker;
    bool enter() override;

private:
    const std::vector<Wave>& waves();
    std::int16_t& row() { return it().own_time; }
    std::int8_t& strong_ones() { return it().charge; }
    void wait();
    void make();
    PlacedState* place_one(const Wave& wave);
    void count();

    // While a strong one is there helpers come: a set of them for each of these
    int helper_set_ = 0;
    int helper_ = 0;
};

}  // namespace game
