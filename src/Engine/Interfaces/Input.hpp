#pragma once
// Keyboard, gamepad or whatever the machine has, as the game's own actions.
#include "Engine/Input/Actions.hpp"
#include "Engine/Input/ButtonMap.hpp"
#include "Engine/Input/ButtonSign.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace engine {

class InputChoice;

class InputDevice {
public:
    virtual ~InputDevice() = default;
    virtual Actions held() = 0;
    // Of the picture; once for each press
    virtual bool asks_for_other_size() { return false; }
    // On the button that does this; menus and texts show it. It can change from step to step. Not for the directions
    virtual ButtonSign sign_of(Action action) const { return {ButtonSign::Kind::round, action == Action::back || action == Action::attack ? "B" : "A"}; }

    // For a player who wants other buttons. nullptr: this machine has only the usual ones
    virtual ButtonMap* map() { return nullptr; }
    // A button that can be chosen and was pressed since the last call
    virtual std::optional<int> newly_pressed() { return std::nullopt; }
    // For the settings, always the same; and as it is written on the button, for the player
    virtual std::string name_of(int /*button*/) const { return {}; }
    virtual std::string label_of(int button) const { return name_of(button); }
    virtual std::optional<int> button_named(std::string_view /*name*/) const { return std::nullopt; }

    // Digits, dots and colons that were typed since the last call, and '\b' for each letter to be taken back. Only a keyboard has them
    virtual std::string typed() { return {}; }
    // The device that was used has gone since the last call
    virtual bool was_lost() { return false; }

    // Where there are a keyboard and controllers, all of the above is about the one that is used now. nullptr: there is nothing to choose
    virtual InputChoice* choice() { return nullptr; }
};

}  // namespace engine
