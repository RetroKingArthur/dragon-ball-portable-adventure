#pragma once
// The logos at the start: each fades in, stays a while and fades out. All but the first can be cut short with a button.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Engine/Audio/SoundMachine.hpp"
#include "Game/Screens/Screen.hpp"

#include <string>
#include <vector>

namespace game {

class Logos final : public Screen {
public:
    Logos(const engine::Assets& assets, engine::Display& display, engine::sound::SoundMachine& sound);

    bool step(const Input& input) override;

private:
    enum class State { start, first, fade_in, show, fade_out, pause, end };

    struct Logo {
        std::string picture;
        int background;
        int palette;
        int x;
        int y;
        // In steps
        int fade_in;
        int fade_out;
        int show;
        int pause;
    };

    const Logo& logo() const { return logos_[number_]; }
    void change_to(State state, int length);
    void begin_logo();
    void begin_fade_out();
    int faded() const { return time_ * engine::Display::black / length_; }

    const engine::Assets& assets_;
    engine::Display& display_;
    engine::sound::SoundMachine& sound_;
    State state_ = State::start;
    std::vector<Logo> logos_;
    std::size_t number_ = 0;
    int time_ = 0;
    int length_ = 0;
    bool hurry_ = false;  // a button was pressed: on to the next logo, with shorter times
};

}  // namespace game
