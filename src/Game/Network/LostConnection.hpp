#pragma once
// The message that nothing comes from the other player any more. A button leads back to the network menu.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class LostConnection final : public Screen {
public:
    explicit LostConnection(const ScreenTools& tools) : tools_(tools), fade_(tools.display), sprites_(tools) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { fade_in, wait, fade_out, leave };

    const ScreenTools& tools_;
    engine::Fade fade_;
    MenuSprites sprites_;
    engine::Sprite text_;
    State state_ = State::fade_in;
    int blink_ = 0;  // steps
};

}  // namespace game
