#include "Platform/Desktop/System/Platform.hpp"

#include <SDL3/SDL.h>

#include <stdexcept>
#include <string>

namespace platforms::desktop {

SdlEnd::~SdlEnd() { SDL_Quit(); }

void Desktop::start() {
    // Otherwise macOS moves a window that takes the whole screen to a desktop of its own, and shows how it grows
    SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "0");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) throw std::runtime_error(std::string("SDL does not start: ") + SDL_GetError());
}

std::vector<std::string> Desktop::languages() const {
    std::vector<std::string> result;
    int count = 0;
    SDL_Locale** const all = SDL_GetPreferredLocales(&count);
    for (int i = 0; all != nullptr && i < count; ++i) result.emplace_back(all[i]->language);
    SDL_free(static_cast<void*>(all));
    return result;
}

bool Desktop::goes_on() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT: return false;
        case SDL_EVENT_KEY_DOWN:
            if (!event.key.repeat && (event.key.key == SDLK_F11 || (event.key.key == SDLK_RETURN && (event.key.mod & SDL_KMOD_ALT) != 0)))
                window_.set_full(!window_.is_full());
            controls_.key_down(event.key.key, (event.key.mod & SDL_KMOD_SHIFT) != 0);
            break;
        case SDL_EVENT_GAMEPAD_ADDED: controls_.gamepad_came(event.gdevice.which); break;
        case SDL_EVENT_GAMEPAD_REMOVED: controls_.gamepad_went(event.gdevice.which); break;
        default: break;
        }
    }
    return true;
}

}  // namespace platforms::desktop
