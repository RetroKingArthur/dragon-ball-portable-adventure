#pragma once
// Dust, sparks and pieces: they come up where something happens and go away by themselves. They touch nobody.
#include "Game/Screens/Stage.hpp"
#include "Game/Things/Surroundings.hpp"

namespace game {

class Puff : public Screen {
public:
    // Who it comes from
    struct Maker {
        Body::Pair place;
        bool looks_left = false;
        bool belongs_to_scene = false;
        bool is_player = false;
        std::uint32_t name = 0;

        static Maker of(const ThingState& thing, Surroundings& around);
    };
    // In pixels from the maker; `x` is in front of it
    struct From {
        int x = 0;
        int y = 0;
    };
    struct Plan {
        engine::AnimationName animation;
        Body::Pair speed;  // to the right, turned round for those who look to the left
        Body::Pair acceleration;
        enum class End : std::uint8_t { shows_last, hides_last, stays_then, time } end = End::shows_last;  // when the animation ends, or after some steps
        int steps = 0;
        bool repeats = false;
        bool belongs_to_scene = false;
        bool goes_with_level = false;  // away when the level is over
        bool early = false;            // has its turn before most others
        bool twin = false;             // is there a second time, mirrored, and goes the other way
        bool leaves_trail = false;
    };
    Puff(const ScreenTools& tools, Surroundings& around, const Maker& maker, From from, const Plan& plan);

    bool step(const Input& input) final;
    bool early() const { return plan_.early; }

    static Plan dust(const Maker& maker);
    static Plan short_dust();
    static Plan dust_at_feet();
    static Plan trail();
    static Plan drop();
    static Plan moving(engine::AnimationName animation, Body::Pair speed, Body::Pair acceleration, Surroundings& around);

protected:
    virtual void behave();
    virtual void move();

    const ScreenTools& tools_;
    Surroundings& around_;
    Body body_;
    engine::Sprite sprite_;
    bool hidden_ = false;
    std::uint32_t maker_;

private:
    void animate();
    void show(Body::Pair place);

    Plan plan_;
    Body::Pair start_;
    int left_ = 0;  // steps
    int age_ = 0;   // of the animation, in sixteenths of a step
    bool ended_ = false;
    bool gone_ = false;
};

// Where a hit lands. It flies off in one of eight directions.
class Spark final : public Puff {
public:
    Spark(const ScreenTools& tools, Surroundings& around, const Maker& maker, Body::Pair place);
    void begin() override;
};

// A piece of something that broke: falls, jumps up once and blinks until it is out of the picture
class Debris final : public Puff {
public:
    enum class Kind : std::uint8_t { any_of_two, any_of_three, any_of_five };
    enum class Start : std::uint8_t { flies_up, flies_aside, only_falls };
    Debris(const ScreenTools& tools, Surroundings& around, const Maker& maker, From from, Kind kind, Start start);
    void begin() override;
    // Of what has broken
    void set_palette(int palette) { sprite_.palette = palette; }

private:
    void behave() override;
    void move() override;

    Kind kind_;
    Start start_kind_;
    int since_jump_ = 0;
};

// What a thing makes. `colours`: the palette of what has broken, 0: that of its picture
void puff(Surroundings& around, const ThingState& maker, Puff::From from, const Puff::Plan& plan);
void dust(Surroundings& around, const ThingState& maker, Puff::From from);
void spark(Surroundings& around, const ThingState& maker, Body::Pair place);
void debris(Surroundings& around, const ThingState& maker, Puff::From from, Debris::Kind kind, Debris::Start start, int colours = 0);

}  // namespace game
