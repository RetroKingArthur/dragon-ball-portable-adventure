#pragma once
// What the player chooses about buttons: which one does what, and whether a keyboard or a controller is used where there are both. Kept in the settings.
#include "App/Settings/KeptButtons.hpp"
#include "Engine/Interfaces/InputChoice.hpp"
#include "Game/Menus/PlayerChoices.hpp"

#include <string>
#include <vector>

namespace program {

class PlayerControls {
public:
    PlayerControls(engine::InputDevice& buttons, const Options& options, KeepSetting keep_setting);

    // At the start. False: some buttons in the settings do not fit together or are not known, and the usual ones are used
    bool take_kept();

    game::PlayerChoices::Devices devices() const;
    void change_device(int by);
    void keep_device();

    bool has_buttons_to_choose() const { return buttons_.map() != nullptr; }
    std::string buttons_of(engine::Action action) const { return KeptButtons::list_of(buttons_, buttons_.map()->buttons_of(action), &engine::InputDevice::label_of); }
    void begin_to_wait() { buttons_.newly_pressed(); }
    bool take_button_for(engine::Action action);
    void take_usual_buttons() { buttons_.map()->take_usual(); }
    void keep_buttons();

private:
    engine::InputDevice& buttons_;
    engine::InputChoice* const choice_ = buttons_.choice();  // nullptr: there is only one device
    const KeepSetting keep_setting_;
    engine::InputUse kept_use_;
    std::vector<KeptButtons> kept_;  // one for each device
};

}  // namespace program
