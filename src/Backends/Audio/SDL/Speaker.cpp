#include "Backends/Audio/SDL/Speaker.hpp"

#include <SDL3/SDL.h>

namespace platforms::sdl {

void Speaker::open() {
    const SDL_AudioSpec format{SDL_AUDIO_S16, 2, rate()};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, nullptr, nullptr);
    if (stream_ == nullptr)
        SDL_Log("no sound: %s", SDL_GetError());  // the game can be played without
    else
        SDL_ResumeAudioStreamDevice(stream_);
}

Speaker::~Speaker() { SDL_DestroyAudioStream(stream_); }

void Speaker::add(std::span<const std::int16_t> samples) {
    if (stream_ != nullptr) SDL_PutAudioStreamData(stream_, samples.data(), static_cast<int>(samples.size_bytes()));
}

int Speaker::waiting() const {
    return stream_ == nullptr ? 0 : SDL_GetAudioStreamQueued(stream_) / static_cast<int>(2 * sizeof(std::int16_t));
}

}  // namespace platforms::sdl
