#pragma once
// One controller that is plugged in, through SDL: which of its buttons are held.
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

struct SDL_Gamepad;

namespace platforms::sdl {

enum class PadMake { unknown, xbox, xbox_360, playstation_3, playstation_4, playstation_5, nintendo, gamecube };

// With the names of the Xbox controller. A, B, X and Y are those with these letters, also where they lie elsewhere; without letters those at the same places. The first ones can be chosen for an action, `right` and what follows only move
enum class PadButton { a, b, x, y, lb, rb, lt, rt, view, menu, ls, rs, right, left, up, down };
using PadButtons = std::uint32_t;  // one bit for each
constexpr PadButtons bit_of(PadButton button) { return 1u << static_cast<unsigned>(button); }

// A trigger or a stick in one direction, as a button. It has to come back a good way before it can be pressed again: so one that trembles or does not
// quite return to its middle does nothing
class Lever {
public:
    bool look(int value);  // up to 32767

private:
    bool is_pressed_ = false;
};

class Gamepad {
public:
    // The number that SDL gives it
    explicit Gamepad(std::uint32_t number);

    bool is_open() const { return gamepad_ != nullptr; }
    std::uint32_t number() const { return number_; }
    PadMake make() const;
    // Once in each step. Whether something was pressed or clearly moved since the last one
    bool look();
    PadButtons held() const { return held_; }  // when it was looked at

private:
    struct Close {
        void operator()(SDL_Gamepad* gamepad) const;
    };
    PadButtons read();

    std::uint32_t number_;
    std::unique_ptr<SDL_Gamepad, Close> gamepad_;
    std::vector<std::pair<int, PadButton>> buttons_;  // SDL's numbers
    Lever left_trigger_, right_trigger_, right_, left_, up_, down_;
    PadButtons held_ = 0;
    bool was_looked_at_ = false;
};

}  // namespace platforms::sdl
