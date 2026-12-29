#pragma once
// A move of a character. What all have in common, above all how they begin, stands in the plan; each kind is a class that knows how it goes on.
#include "Game/Player/Moves/PlayerPowers.hpp"
#include "Game/Player/Moves/MovePlan.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Things/Hits.hpp"

#include <memory>

namespace game {

class PlayerMoves;

class PlayerMove {
public:
    PlayerMove(PlayerMoves& all, const MovePlan& plan);
    PlayerMove(const PlayerMove&) = delete;
    PlayerMove& operator=(const PlayerMove&) = delete;
    virtual ~PlayerMove() = default;

    const MovePlan& plan() const { return plan_; }
    // What he does then has this number; some moves go on as another one
    void goes_on_as(std::uint32_t number) { number_ = number; }
    std::uint32_t number() const { return number_; }

    virtual void begin();
    virtual void step() = 0;

protected:
    static constexpr auto box = ThingState::strike_box;
    PlayerState& me();
    Surroundings& around();
    PlayerPowers& powers();
    void begin_other(const char* move);
    void stand() { player_.start(Act::stand); }
    // Another look follows
    void look(int action);
    int action() const { return player_.it().action; }

    // Again and again in the steps of moves:
    // the box that strikes is there
    bool strikes_now();
    // the animation is so old now
    bool is(int age) { return me().age == age; }
    // Dust when he comes down while it goes on. True then
    enum class Lands : std::uint8_t { softly, like_heavy_ones };
    bool lands(Lands how = Lands::softly);
    void stay_on_ground();  // no speed downwards there
    // The ones he can begin then. True if one has begun
    using Next = MovePlan::Next;
    bool goes_on_with(std::initializer_list<Next> moves);
    bool goes_on_with(const std::vector<Next>& moves);
    // Once
    void shock(std::int16_t& done, const MovePlan::Shock& how);
    // Dust behind him while he slides
    bool slides_fast(int faster_than);
    // The strike of the plan, with everything that changes it
    void set_strike(int blows_before, bool ran);
    void strike_with(int number, bool half);
    // `strikes::Bits`
    void add_to_strike(std::uint32_t what) { me().does[box] |= what; }
    void stop_both_shortly() { add_to_strike(Touchable::stops_shortly); }
    void push_with(int x, int y);
    void more_power(int more) { me().extra_power[box] = static_cast<std::int16_t>(me().extra_power[box] + more); }
    int number_in_plan(const char* name, int otherwise = 0) const;
    int element_in_plan(const char* name, std::size_t at) const;

    // They fly by themselves then. `from`: in front of him
    void shoot(Body::Pair from, Body::Pair speed, Body::Pair acceleration, int strike);
    // In a direction with a random part: 1024 are a full turn
    void spray(Body::Pair from, int strike);
    ThingState* send_missile(Body::Pair from, int speed, int acceleration, int waits, int turn, int steps, int strike);
    void send_rocket(Body::Pair from, int speed, int acceleration, int strike);
    void keep(const ThingState* thing);  // as what he waits for

    PlayerMoves& all_;
    Player& player_;

private:
    const MovePlan& plan_;
    std::uint32_t number_ = 0;
};

// Goes on as its plan says
class PlainBlow : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void step() override;

private:
    bool push();
    bool look_is_over();
};

// All moves of all characters
class PlayerMoves final : public CharacterMoves {
public:
    PlayerMoves(Player& player, const engine::Json& table);
    ~PlayerMoves() override;

    bool strike() override;
    void send_wave() override;
    void step(std::uint32_t number) override { moves_.at(number)->step(); }

    void at(PlayerMoment moment) override;
    void begin_special() override { begin("special"); }
    bool slides_when_landing() override;

    void begin(const std::string& name);
    Player& player() { return player_; }
    PlayerPowers& powers() { return powers_; }

    std::size_t count() const { return moves_.size(); }
    // As "krillin/first"; the common ones have no name before it
    const std::string& name_of(std::uint32_t number) const { return moves_.at(number)->plan().name; }

private:
    struct Answers {
        std::vector<Answer> all;
        std::string wave;
        std::vector<std::string> habits;
    };
    std::unique_ptr<PlayerMove> make(const MovePlan& plan);
    void add(const std::string& of, const engine::Json& moves);
    PlayerMove* find(const std::string& name);
    bool does(const std::string& name);
    bool fits(const Answer& answer);

    Player& player_;
    PlayerPowers powers_;
    std::vector<std::unique_ptr<const MovePlan>> plans_;
    std::vector<std::unique_ptr<PlayerMove>> moves_;
    std::vector<Answers> answers_;  // of each character
};

}  // namespace game
