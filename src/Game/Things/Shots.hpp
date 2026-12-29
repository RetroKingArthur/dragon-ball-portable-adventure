#pragma once
// What flies through a level and strikes: bullets, rockets, missiles that find their way, grenades, and what is left when something explodes.
#include "Game/Things/Thing.hpp"

namespace game {

class Shot : public Helper {
public:
    Shot(Surroundings& around, ThingState& shooter) : Helper(around, &shooter) {}

protected:
    bool is_from_player() { return maker()->kind == ThingState::Kind::player; }  // only while it enters
    // `from` the shooter, in pixels; `x` is in front of him
    void put_before(Body::Pair from);
    // Only those that strike themselves touch it
    void only_meets_strikes();
    // One of the places for pictures that the player has, one after the other
    struct Places {
        std::uint32_t first = 0;
        int size = 0;
        int count = 0;
    };
    void take_next_place(const Places& places, engine::AnimationName animation);

    static std::uint32_t strike_of(const ThingState& other);
    // Somebody has sent it back, so it is his, and strikes the others. It gets stronger.
    void turn_against_others();
    void belongs_to(ThingState& other);
    // The common end
    void burst();
};

class Bullet final : public Shot {
public:
    struct Plan {
        Body::Pair from;  // the one who shoots, in pixels; `x` is in front of him
        Body::Pair speed;
        Body::Pair acceleration;
        int strike = 0;
    };
    Bullet(Surroundings& around, ThingState& shooter, const Plan& plan) : Shot(around, shooter), plan_(plan) {}
    bool enter() override;
    // A guard can send it back
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void fly_back(ThingState& other);
    void go_out();
    Plan plan_;
};

class Missile final : public Shot {
public:
    struct Plan {
        Body::Pair from;
        int speed = 0;
        int acceleration = 0;
        int waits = 0;  // steps between two turns
        int turn = 0;   // at most this far, see engine::full_turn
        int steps = 0;  // that it looks for somebody
        int strike = 0;
    };
    Missile(Surroundings& around, ThingState& shooter, const Plan& plan);
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void give_look();
    void look_like_players();
    void find_somebody();
    void go(int angle);
    int angle_to(const ThingState& goal);
    void faster() { speed_ = static_cast<std::int16_t>(speed_ + plan_.acceleration); }

    Plan plan_;
    std::int16_t speed_;
    int character_ = 0;  // of the player who has sent it
};

class Rocket final : public Shot {
public:
    using Plan = Bullet::Plan;
    Rocket(Surroundings& around, ThingState& shooter, const Plan& plan) : Shot(around, shooter), plan_(plan) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void look_like_players();
    void give_look();
    Plan plan_;
};

// Jumps up once from the ground
class Grenade final : public Shot {
public:
    Grenade(Surroundings& around, ThingState& thrower, Body::Pair from) : Shot(around, thrower), from_(from) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void fly_off();
    Body::Pair from_;
};

// Falls down from somebody who flies
class Bomb : public Shot {
public:
    using Shot::Shot;
    bool enter() override;
    void hit_by(ThingState& other) override;

protected:
    enum class Does : std::uint8_t { hangs, falls, explodes };
    void behave() override;
    virtual void hang() {}
    virtual void fall();
    virtual void explode();
    bool show_bomb(int variant);
    void begin_to_fall();

    Does does_ = Does::falls;
};

// Strikes everything near it
class Explosion final : public Helper {
public:
    Explosion(Surroundings& around, ThingState& what, int strike) : Helper(around, &what), strike_(strike) {}
    bool enter() override;

private:
    void behave() override;
    void reach(int far) { me().set_picture_box(ThingState::strike_box, {-far, -far, far, far}); }
    int strike_;
};

}  // namespace game
