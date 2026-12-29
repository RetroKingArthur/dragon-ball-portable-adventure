#include "Platform/Desktop/Log/ComputerMessages.hpp"

#include <SDL3/SDL.h>

#include <string>

namespace platforms::desktop {
namespace {

#ifdef _WIN32
constexpr bool has_console = false;
#else
constexpr bool has_console = true;
#endif

void show(SDL_MessageBoxFlags kind, std::string_view text) {
    if (!has_console) SDL_ShowSimpleMessageBox(kind, "Dragon Ball", std::string(text).c_str(), nullptr);
}

}  // namespace

void ComputerMessages::tell(std::string_view text) {
    console_.tell(text);
    show(SDL_MESSAGEBOX_INFORMATION, text);
}

void ComputerMessages::tell_mistake(std::string_view text) {
    console_.tell_mistake(text);
    show(SDL_MESSAGEBOX_ERROR, text);
}

}  // namespace platforms::desktop
