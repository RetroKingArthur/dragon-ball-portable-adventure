#pragma once
// What everything in a level does in the same way: it behaves, moves, touches the ground, is drawn, and can meet others.
#include "Game/Things/Surroundings.hpp"
#include "Game/Things/ThingData.hpp"

namespace game {

class Thing : public Screen {
public:
    explicit Thing(Surroundings& around) : around_(around) {}

    // Its numbers, before anything else happens
    void give(ThingState& state) { state_ = &state; }
    const ThingState& state() const { return *state_; }

    // It takes its place in the level. False if there is no room for its picture; then it does not come.
    virtual bool enter() = 0;
    bool step(const Input& input) override;
    // When it goes, whatever the reason
    virtual void leave() { around_.pictures().take_back(me()); }
    // One of its boxes has met one of `other`
    virtual void hit_by(ThingState&) {}

    static void clear(ThingState& state);

protected:
    ThingState& me() { return *state_; }
    ThingState* owner() { return around_.find(me().owner); }

    virtual void behave() = 0;
    virtual void draw();
    // It goes away then
    virtual bool is_far();

    // It stands still while others go on
    bool waits();
    // False when it is time to end it
    bool goes_on();
    void behave_and_move();
    void move();

    void animate() { animate(me().sprite); }
    void animate(ThingSprite& sprite);
    // For what is made of several pictures: its own age has nothing to do with this one. True if it was at its end.
    bool animate_apart(ThingSprite& sprite);
    void show_at(Body::Pair place) { show_at(place, me().sprite); }
    void show_at(Body::Pair place, ThingSprite& sprite);
    // Its own picture. False if there is no room for the tiles.
    enum class InOrder : int {};  // the smaller ones are in front, 16 is usual
    bool give_picture(int tiles, engine::AnimationName animation, Colours colours = Colours::shared) { return around_.pictures().give(me(), tiles, animation, colours); }
    bool give_picture(int tiles, engine::AnimationName animation, InOrder order) {
        const bool has_room = give_picture(tiles, animation);
        me().sprite.set_order(static_cast<int>(order));
        return has_room;
    }
    // The animation begins again from its start
    void begin_animation(engine::AnimationName animation);

    // Gives the box what this strike does. `own`: the power is always the same, as for everything that the player sends
    enum class Power : std::uint8_t { by_setting, own };
    void strike(int number, ThingState::Box box = ThingState::strike_box, Power power = Power::by_setting) { set_strike(me(), around_, number, box, power); }
    static void set_strike(ThingState& thing, Surroundings& around, int number, ThingState::Box box, Power power);

    // Where the box of this thing and that of `other` have met
    Body::Pair meeting_point(const ThingState& other);

    // What is left of a damage, or added to it, by chance
    int vary_damage(int damage);
    int chance(int count) { return around_.tools().random.next() & (count - 1); }  // 0 to `count` - 1, a power of two

    Surroundings& around_;

private:
    void go_with_owner();
    ThingState* state_ = nullptr;
};

// Made by somebody: shots, waves, what they leave behind
class Helper : public Thing {
public:
    Helper(Surroundings& around, ThingState* maker) : Thing(around), maker_(maker) {}

protected:
    // Takes place, side and strength from its maker, and strikes for the player or against him
    void begin_as_shot();
    // Only to be seen
    void begin_as_look();
    ThingState* maker() { return maker_; }  // only while it enters

private:
    ThingState* maker_;
};

// A picture that is shown once and goes
class Flash final : public Helper {
public:
    struct Look {
        engine::AnimationName animation;
        std::optional<Body::Pair> place;  // otherwise that of its maker
    };
    Flash(Surroundings& around, ThingState* maker, Look look) : Helper(around, maker), look_(look) {}
    bool enter() override;

private:
    void behave() override { me().flags.gone |= me().flags.ended; }
    Look look_;
};

// nullptr if there was no room for it
ThingState* flash(Surroundings& around, ThingState* maker, engine::AnimationName animation);
ThingState* flash_at(Surroundings& around, ThingState* maker, Body::Pair place, engine::AnimationName animation);
// The flashes from `first` to before `end` of a large one, in front of everything
void burst(Surroundings& around, ThingState& maker, int first, int end);

}  // namespace game
