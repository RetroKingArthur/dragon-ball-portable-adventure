#pragma once
// A picture in front of a menu's background.
#include "Game/Screens/Stage.hpp"

#include <memory>

namespace game {

enum class MenuPicture : std::uint8_t { title, options, long_choice };

// It stays as long as the menu keeps it
std::unique_ptr<Companion> open_menu_picture(const ScreenTools& tools, MenuPicture picture);

}  // namespace game
