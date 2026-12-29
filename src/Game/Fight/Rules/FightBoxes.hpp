#pragma once
// Blows, guards, throws and beams as boxes: what those of the two do to each other in a step.
#include "Game/Fight/Fighters/Fighter.hpp"
#include "Game/Fight/Fight.hpp"

#include <array>
#include <vector>

namespace game {

// What a box means. The numbers are also in the data.
namespace box {
inline constexpr std::uint32_t reach = 0x1;  // somebody is near enough
inline constexpr std::uint32_t blow = 0x2;
inline constexpr std::uint32_t throws_down = 0x8;
inline constexpr std::uint32_t throws_up = 0x10;
inline constexpr std::uint32_t throws_from_above = 0x20;
inline constexpr std::uint32_t cannot_be_parried = 0x40;
inline constexpr std::uint32_t parry = 0x80;
inline constexpr std::uint32_t guard = 0x100;
inline constexpr std::uint32_t half_for_guard = 0x200;
inline constexpr std::uint32_t beam = 0x400;
inline constexpr std::uint32_t first_grip = 0x800;
inline constexpr std::uint32_t second_grip = 0x1000;
inline constexpr std::uint32_t third_grip = 0x2000;
}  // namespace box

struct FightBox {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    std::uint32_t meaning = 0;
    int counter = 0;  // for the state of the one who guards against it
    bool meets(const FightBox& other) const;
};

class FightBoxes final : public Screen {
public:
    using Two = TwoFighters;
    FightBoxes(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightMoment& moment, FightEffects* const& effects, FightCamera* const& camera, Two& two)
        : tools_(tools), data_(data), sight_(sight), moment_(moment), effects_(effects), camera_(camera), two_(two) {}

    bool step(const Input& input) override;

    void add(int side, const FightBox& box);
    // `shape`: from the place of the fighter, for one who looks to the right
    void add_to(const Fighter& fighter, const FighterShape& shape, std::uint32_t meaning, int counter);
    static FightBox around(const Fighter& fighter, const FighterShape& shape);
    void clear();

    void stand_still() { stands_still_ = true; }
    void go_on() { stands_still_ = false; }
    void stop_hits() {
        hits_are_off_ = true;
        stands_still_ = false;
    }

private:
    enum class Next : std::uint8_t { box, first_box, nothing };
    using Boxes = std::vector<FightBox>;

    void check();
    Next meet(Fighter& a, const FightBox& mine, Fighter& b, const FightBox& other);
    bool grips(Fighter& a, const FightBox& mine, Fighter& b, const FightBox& other);
    void grip(Fighter& who, Fighter& whom, std::uint32_t kind);
    void parry(Fighter& who, Fighter& striker, const FightBox& blow);
    void guard(Fighter& who, Fighter& striker, const FightBox& blow, bool with_box);
    void compare(Fighter& a, const FightBox& mine, Fighter& b);
    // True if the step is over
    bool strike(Fighter& who, const Boxes& boxes, Fighter& whom, const FightBox& body);
    void hit(Fighter& who, const FightBox& blow, Fighter& whom);
    void break_guard(Fighter& whom, Fighter& striker);
    void show(int effect, const Fighter& look);
    void shake(Fighter& fighter, int kind, int steps);
    int& hits_of(const Fighter& fighter) { return moment_.hits[static_cast<std::size_t>(fighter.side)]; }

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    FightMoment& moment_;
    // These begin after it
    FightEffects* const& effects_;
    FightCamera* const& camera_;
    Two& two_;
    std::array<Boxes, 2> boxes_;
    FightCamera::Place centre_;
    bool stands_still_ = false;
    bool hits_are_off_ = false;
};

// Pushes the two apart, moves them by their speeds and keeps them on the floor, in the stage and in the view
class FightMovement final : public Screen {
public:
    FightMovement(const FightData& data, FightMoment& moment, FightCamera* const& camera, FightBoxes& boxes, FightBoxes::Two& two)
        : data_(data), moment_(moment), camera_(camera), boxes_(boxes), two_(two) {}
    bool step(const Input& input) override;
    void stand_still() { stands_still_ = true; }
    void go_on() { stands_still_ = false; }

private:
    bool push_apart();
    void move(Fighter& fighter, bool keeps_away);
    void keep_in_stage(Fighter& fighter);
    void keep_in_view(Fighter& fighter);

    const FightData& data_;
    FightMoment& moment_;
    FightCamera* const& camera_;
    FightBoxes& boxes_;
    FightBoxes::Two& two_;
    bool stands_still_ = false;
};

}  // namespace game
