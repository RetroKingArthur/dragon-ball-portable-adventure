#include "Platform/Desktop/Files/FileSystem.hpp"

#include <SDL3/SDL.h>

namespace platforms::desktop {

std::filesystem::path ComputerFiles::own_folder() const {
    // The setup puts dragonball.data there: Tools/Setup/install/game_folder.py has the same name
    char* path = SDL_GetPrefPath("", "Advanced Adventure");
    std::filesystem::path result = path != nullptr ? path : ".";
    SDL_free(path);
    return result;
}

std::filesystem::path ComputerFiles::program_folder() const {
    const char* const path = SDL_GetBasePath();
    if (path == nullptr) return ".";
    // On a Mac the program is inside of NAME.app/Contents: what lies beside it lies beside the .app
    for (std::filesystem::path folder = path; folder.has_relative_path(); folder = folder.parent_path())
        if (folder.extension() == ".app") return folder.parent_path();
    return path;
}

}  // namespace platforms::desktop
