#pragma once
// Everything the program gets from the machine it runs on. The main.cpp of a machine makes its own version of each part, hands them over with
// install() and calls program::run(). Another machine needs its own version of each, and a Main.cpp.
#include "Engine/Interfaces/Input.hpp"
#include "Engine/Interfaces/Time.hpp"
#include "Engine/Interfaces/FileSystem.hpp"
#include "Engine/Interfaces/Messages.hpp"
#include "Engine/Interfaces/Renderer.hpp"
#include "Engine/Interfaces/Screen.hpp"
#include "Engine/Interfaces/Audio.hpp"
#include "Engine/Interfaces/SaveStorage.hpp"
#include "Engine/Interfaces/Platform.hpp"
#include "Engine/Interfaces/Network.hpp"

#include <functional>

namespace engine {

struct Services {
    System* system = nullptr;
    Files* files = nullptr;
    Messages* messages = nullptr;
    Clock* clock = nullptr;
    Screen* screen = nullptr;
    Renderer* renderer = nullptr;  // that draws for it
    Sound* sound = nullptr;
    InputDevice* buttons = nullptr;
    SaveStorage* saves = nullptr;  // where this machine keeps the saved games
    Network* network = nullptr;    // may be missing: then nobody can be reached
    std::function<std::unique_ptr<SaveStorage>(const std::filesystem::path& folder)> saves_in;  // the same somewhere else, when that was asked for
};

// The parts have to stay until the program ends. Throws std::logic_error when one is missing.
void install(const Services& services);
const Services& services();

}  // namespace engine
