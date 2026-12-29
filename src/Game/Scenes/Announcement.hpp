#pragma once
// A single text on black that nobody has to read to its end: it goes on by itself. Between the scenes of the tournament.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Scenes/TextBox.hpp"

namespace game {

struct Announcement {
    int book = 0;
    int text = 0;
    int next_scene = 0;
};

// nullptr: this scene is none
const Announcement* find_announcement(int scene);

class AnnouncementScene final : public Screen {
public:
    // `tiles`: see TextBox
    AnnouncementScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, const Announcement& announcement, std::uint32_t tiles);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, fade_in, read, begin_fade_out, fade_out, end };

    // True when it has been there long enough
    bool read(const Input& input);

    const ScreenTools& tools_;
    std::unique_ptr<SceneClock> clock_;
    const Announcement& announcement_;
    TextBox box_;
    engine::Fade fade_;
    State state_ = State::start;
    bool complete_ = false;
    int time_ = 0;  // that it has been complete
};

}  // namespace game
