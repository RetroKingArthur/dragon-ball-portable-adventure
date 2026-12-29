#pragma once
// The player in a level: one of 30 characters. What he does now is an act; a part of him knows how it begins and goes on, what differs from character to character is in his
// sheet, and only what a few can do is code of their own (`CharacterMoves`).
#include "Game/Player/PlayerSheet.hpp"
#include "Game/Player/PlayerView.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/Thing.hpp"

#include <array>
#include <functional>
#include <memory>

namespace game {

enum class Act : std::uint8_t {
    none,
    own,  // a move of his character, see Game/Player/Moves
    stand, hover, guard, ride_cloud, walk, run, skid, dash, hop_back, rush,
    jump, high_jump, fall, jump_off_wall, rise_on_pole, dash_in_air,
    grab, swing_round, special, throw_himself, send_wave,
    hurt, thrown, burn, freeze, dizzy, stunned, held,
    enter, watch_scene, pose, get_healthier, get_more_energy, get_stronger,
    count,
};

// The buttons as he keeps them
namespace key {
enum : std::uint16_t { jump = 1, strike = 2, menu = 4, right = 0x10, left = 0x20, up = 0x40, down = 0x80, wave = 0x100, guard = 0x200, sideways = right | left, directions = 0xf0 };
}

class Player;

// Some of the acts, in the same place because they belong together
class PlayerPart {
public:
    explicit PlayerPart(Player& player) : player_(player) {}
    PlayerPart(const PlayerPart&) = delete;
    PlayerPart& operator=(const PlayerPart&) = delete;
    virtual ~PlayerPart() = default;

    virtual void begin(Act act) = 0;
    virtual void step(Act act) = 0;

protected:
    PlayerState& me();
    const PlayerSheet::Speeds& speeds();
    bool can(PlayerSheet::Ability ability);

    Player& player_;
};

// When a character can do something more than the others
enum class PlayerMoment : std::uint8_t { stands, walks, stops_walking, steps_hard, jumps, jumps_high, rises, falls };

// What his character does with the buttons, and besides
class CharacterMoves {
public:
    CharacterMoves() = default;
    CharacterMoves(const CharacterMoves&) = delete;
    CharacterMoves& operator=(const CharacterMoves&) = delete;
    virtual ~CharacterMoves() = default;
    // The button for blows, or the one for the special. False if nothing begins
    virtual bool strike() = 0;
    virtual void send_wave() = 0;
    // The act that is his own
    virtual void step(std::uint32_t act) = 0;
    // After the act of the others has begun; `walks` in each step before anything else
    virtual void at(PlayerMoment moment) = 0;
    // What the button for it does
    virtual void begin_special() = 0;
    // False if he only stands then
    virtual bool slides_when_landing() = 0;
};

class PlayerPains;

// Who knows what
struct PlayerParts {
    std::array<PlayerPart*, static_cast<std::size_t>(Act::count)> of{};
    CharacterMoves* character = nullptr;
    PlayerPains* pains = nullptr;
};

class Player final : public Thing {
public:
    Player(Surroundings& around, const PlayerSheets& sheets) : Thing(around), sheets_(sheets), view_(around) {}
    void know(PlayerParts& parts) { parts_ = &parts; }

    struct Doing {
        Act act = Act::none;
        std::uint32_t own = 0;
        bool operator==(const Doing&) const = default;
    };
    const Doing& doing() const { return doing_; }
    void set_doing(const Doing& doing) { doing_ = doing; }
    bool does(Act act) const { return doing_.act == act; }

    bool enter() override { return true; }
    bool step(const Input& input) override;
    void hit_by(ThingState& other) override;

    PlayerState& it() { return static_cast<PlayerState&>(me()); }
    const PlayerSheets& sheets() const { return sheets_; }
    const PlayerSheet& sheet() { return sheets_.of(it().character); }
    bool can(PlayerSheet::Ability ability) { return (it().abilities & ability) != 0; }
    Surroundings& around() { return around_; }

    void tell(PlayerMoment moment) { parts_->character->at(moment); }
    void begin_special() { parts_->character->begin_special(); }
    void make_cloud();
    void hear_cloud();
    // Another act
    void start(Act act) { part(act).begin(act); }
    // It takes over: `action` says how he looks
    void take_up(Act act, int action);
    void take_up(Doing doing, int action);
    // Everything that an act may have changed is as usual again
    void reset();

    // The animation goes on from there, in steps
    void begin_animation_at(int steps);

    // Its colours change while he charges, and for a moment
    void stop_glowing();
    void flash(const char* flicker);

    // Who can hurt him: everybody; nobody, but he still touches
    void be_touchable();
    void be_safe();
    void hit_with(int strike) { Thing::strike(strike); }
    void hit_plainly_with(int strike) { Thing::strike(strike, ThingState::strike_box, Power::own); }

    void play(int sound) { around_.play(sound); }
    void shake(int strength) { around_.shake(strength); }
    void dust(int x, int y);
    void dust_at_feet();
    void short_dust(int x);  // the same, and it does not stay for long
    void puff(Puff::From from, engine::AnimationName animation, Body::Pair speed, Body::Pair acceleration);
    void show_flash(Body::Pair place, engine::AnimationName animation) { flash_at(around_, &it(), place, animation); }
    // A head that hits the ceiling
    void hit_ceiling();
    int random(int count) { return chance(count); }
    int damage_by_chance(int damage) { return vary_damage(damage); }
    Body::Pair place_of_hit(const ThingState& other) { return meeting_point(other); }
    // One of the cries of his character, one time in `of`, if he is one who cries with such a blow
    void maybe_cry(int of, PlayerSheet::Cries with);

    // --- What many acts look at. `true`: another act has begun, and this one is over.
    bool pressed(std::uint16_t key) { return ((it().pressed | it().kept) & key) != 0; }
    bool held(std::uint16_t key) { return (it().held & key) != 0; }
    bool energy_counts();  // not in two of the small games
    bool falls_out();
    enum class From : std::uint8_t { ground, anywhere };
    bool jumps(From from = From::ground);
    bool strikes();
    bool lets_wave_go();
    bool jumps_off_wall();
    void land();
    void touch_down();  // what is seen and heard of it
    void land_heavily();  // what heavy ones do besides
    // The second time a direction is pressed shortly after the first one
    bool dashes_again();
    void remember_direction();
    void charge();
    // Energy for something else than a wave
    void pay(int energy);
    // The charge is over: how many cells it had, less one
    int take_charge();
    void hum();  // the sound of the charge
    void open_menu();
    // True when he looks down
    bool looks_down();
    void turn_by_buttons();
    bool pressed_ahead();  // the direction he looks to
    bool can_steer() { return !it().more().charges || can(PlayerSheet::moves_while_charging); }
    // How he looks while he charges, instead of what he does
    void show_charging(int begins, int goes_on);

    // --- How he moves
    void slow_down(int by);
    void slow_down() { slow_down(sheet().speeds.brake); }
    void slow_down_flying();  // up and down too
    void slow_down_fast() { slow_down(sheet().speeds.dash_step * 2); }
    void run();    // and walks; some skid before they turn
    void drift();  // keeps looking to the same side
    void move_in_air();
    void leap();             // from a wall
    void hover();            // to all four sides
    void hover_sideways();   // the same, but keeps looking to the same side
    void ride();             // the cloud

private:
    void behave() override;
    PlayerPart& part(Act act) { return *parts_->of.at(static_cast<std::size_t>(act)); }

    void read_buttons(const Input& input);
    void be_unbeatable();
    void count_down();
    void live();
    void be_crushed();
    void move_with_cloud();
    void stay_in_level();
    // The highest speed now
    int most(int usual);
    void stop_at(bool wall) {
        if (wall) it().speed.x = 0;
    }
    void speed_up(int by, int most);
    void turn_and_go(int step, int most);  // a wall stops him afterwards
    void go(int step, int most);           // to any side, without turning
    void climb(int step, int most);

    const PlayerSheets& sheets_;
    PlayerView view_;
    PlayerParts* parts_ = nullptr;
    Doing doing_;
    bool was_stopped_ = false;  // at the beginning of this step
};

inline PlayerState& PlayerPart::me() { return player_.it(); }
inline const PlayerSheet::Speeds& PlayerPart::speeds() { return player_.sheet().speeds; }
inline bool PlayerPart::can(PlayerSheet::Ability ability) { return player_.can(ability); }

}  // namespace game
