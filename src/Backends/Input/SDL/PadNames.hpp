#pragma once
// What is written on the buttons of a controller, by its make.
#include "Backends/Input/SDL/Gamepad.hpp"
#include "Engine/Input/ButtonSign.hpp"

#include <string_view>

namespace platforms::sdl {

std::string_view name_of(PadMake make);  // in capitals, short
std::string_view label_of(PadMake make, PadButton button);
engine::ButtonSign sign_of(PadMake make, PadButton button);

}  // namespace platforms::sdl
