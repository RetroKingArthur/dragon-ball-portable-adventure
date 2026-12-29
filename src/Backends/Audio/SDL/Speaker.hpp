#pragma once
// The loudspeaker, through SDL.
#include "Engine/Interfaces/Audio.hpp"

#include <cstdint>
#include <span>

struct SDL_AudioStream;

namespace platforms::sdl {

class Speaker final : public engine::Sound {
public:
    Speaker() = default;
    ~Speaker() override;
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;

    void open() override;
    int rate() const override { return 48000; }
    void add(std::span<const std::int16_t> samples) override;
    int waiting() const override;

private:
    SDL_AudioStream* stream_ = nullptr;
};

}  // namespace platforms::sdl
