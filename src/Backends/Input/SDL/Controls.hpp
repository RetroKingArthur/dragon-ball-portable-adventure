#pragma once
// Keyboard and controller: the one that is used now, as one device for the game.
#include "Backends/Input/SDL/Controller.hpp"
#include "Backends/Input/SDL/Keyboard.hpp"
#include "Backends/Input/SDL/PadNames.hpp"
#include "Engine/Interfaces/InputChoice.hpp"

#include <utility>

namespace platforms::sdl {

class Controls final : public engine::InputDevice, private engine::InputChoice {
public:
    // Also finds out which one is used from now on
    engine::Actions held() override;
    bool asks_for_other_size() override { return keyboard_.asks_for_other_size(); }  // whatever is played with
    engine::ButtonSign sign_of(engine::Action action) const override { return used().sign_of(action); }
    engine::ButtonMap* map() override { return used().map(); }
    std::optional<int> newly_pressed() override { return used().newly_pressed(); }
    std::string name_of(int button) const override { return used().name_of(button); }
    std::string label_of(int button) const override { return used().label_of(button); }
    bool was_lost() override { return std::exchange(was_lost_, false); }
    std::optional<int> button_named(std::string_view name) const override { return used().button_named(name); }
    engine::InputChoice* choice() override { return this; }
    std::string typed() override { return keyboard_.typed(); }  // whatever is played with

    void key_down(std::uint32_t key, bool with_shift) { keyboard_.take_key(key, with_shift); }

    void gamepad_came(std::uint32_t number) { controller_.came(number); }
    void gamepad_went(std::uint32_t number);

private:
    bool has_controller() const override { return controller_.is_there(); }
    bool uses_controller() const override { return uses_controller_; }
    std::string name_of_controller() const override { return std::string(sdl::name_of(controller_.make())); }
    engine::InputUse use() const override { return use_; }
    void set_use(engine::InputUse use) override { use_ = use; }
    engine::InputDevice& keyboard() override { return keyboard_; }
    engine::InputDevice& controller() override { return controller_; }

    void choose_used();
    engine::InputDevice& used() { return uses_controller_ ? static_cast<engine::InputDevice&>(controller_) : keyboard_; }
    const engine::InputDevice& used() const { return uses_controller_ ? static_cast<const engine::InputDevice&>(controller_) : keyboard_; }

    Keyboard keyboard_;
    Controller controller_;
    engine::InputUse use_ = engine::InputUse::automatic;
    bool uses_controller_ = false;
    bool was_lost_ = false;
};

}  // namespace platforms::sdl
