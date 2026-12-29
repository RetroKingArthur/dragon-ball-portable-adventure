#pragma once
// The buttons of one device as they stand in the settings: puts them into the device at the start, and tells what the player has changed.
#include "App/Settings/Options.hpp"
#include "Engine/Core/Text/Toml.hpp"
#include "Engine/Interfaces/Input.hpp"

#include <functional>
#include <string>
#include <string_view>

namespace program {

// Writes one value into settings.toml
using KeepSetting = std::function<void(std::string_view section, std::string_view key, const engine::Toml::Value& value)>;

class KeptButtons {
public:
    // `section` of the settings, and what was in it
    KeptButtons(engine::InputDevice& device, std::string_view section, const ButtonNames& names) : device_(device), section_(section), names_(names) {}

    // Those that are not named are the usual ones. When that does not fit together, all are, and this is false
    bool take();
    void keep(const KeepSetting& keep_setting);
    // With commas between them
    using Name = std::string (engine::InputDevice::*)(int button) const;
    static std::string list_of(const engine::InputDevice& device, const std::vector<int>& buttons, Name name);

private:
    engine::InputDevice& device_;
    std::string_view section_;
    ButtonNames names_;
};

}  // namespace program
