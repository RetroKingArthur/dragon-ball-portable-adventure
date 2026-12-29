#pragma once
// The network mode: from the choice of the way to another player to the lobby, page by page on the panel of the options.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class NetworkScreen final : public Screen {
public:
    enum class First : std::uint8_t { ways, lobby };  // the page that it begins with, if nothing has ended meanwhile

    NetworkScreen(const ScreenTools& tools, First first);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, wait_for_background, fade_in, runs, begin_fade_out, fade_out, leave };

    void load();
    void write();
    void step_page(const Input& input);
    void draw();
    void leave();

    const ScreenTools& tools_;
    MenuLayout layout_;
    engine::Fade fade_;
    MenuSprites sprites_;
    MenuPanel panel_;
    std::unique_ptr<NetworkPage> page_;
    State state_ = State::load;
    int waited_ = 0;
    bool to_match_ = false;

    std::array<engine::Sprite, 2> title_, signs_;
    engine::Sprite ball_;
    std::unique_ptr<Companion> background_;
};

}  // namespace game
