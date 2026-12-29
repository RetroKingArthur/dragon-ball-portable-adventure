#pragma once
// The controller, whichever of those that are plugged in was used last.
#include "Backends/Input/SDL/Gamepad.hpp"
#include "Engine/Interfaces/Input.hpp"

#include <vector>

namespace platforms::sdl {

// Stick or cross, and usually A jump, X or B attack, LB guard, RB charge, VIEW menu, MENU pause.
class Controller final : public engine::InputDevice {
public:
    engine::Actions held() override;
    engine::ButtonSign sign_of(engine::Action action) const override;
    engine::ButtonMap* map() override { return &map_; }
    std::optional<int> newly_pressed() override;
    std::string name_of(int button) const override;  // as on an Xbox controller, whichever it is
    std::string label_of(int button) const override;
    std::optional<int> button_named(std::string_view name) const override;

    bool is_there() const { return !gamepads_.empty(); }
    PadMake make() const { return is_there() ? gamepads_[used_].make() : PadMake::unknown; }
    // Once in each step, before anything else is asked: whether somebody has used one since the last call
    bool was_used();
    // With SDL's numbers
    void came(std::uint32_t number);
    bool went(std::uint32_t number);  // true: it was the one that is used

private:
    static engine::ButtonMap usual();
    PadButtons pressed_now() const { return is_there() ? gamepads_[used_].held() : 0; }

    engine::ButtonMap map_ = usual();
    std::vector<Gamepad> gamepads_;
    std::size_t used_ = 0;           // the last one, or the first
    PadButtons chosen_before_ = ~0u;  // of newly_pressed()
};

}  // namespace platforms::sdl
