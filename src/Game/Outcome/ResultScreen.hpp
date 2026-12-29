#pragma once
// "Congratulations!" after a survival, the bosses on parade or the small fry fight, and the notes about what that unlocks.
#include "Game/Screens/Stage.hpp"

#include <string>
#include <vector>

namespace game {

class ResultScreen final : public Screen {
public:
    enum class After : std::uint8_t { survival, boss_parade, small_fry };
    ResultScreen(const ScreenTools& tools, After what);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { open, load, begin_fade_in, fade_in, wait, begin_fade_out, fade_out, faded_out, unlock, show_note, wait_for_note, end, leave };

    void open();
    void load();
    // One of the pictures, `palettes`: how many of its own go to `palette` and the following ones
    void show(const std::string& picture, int background, int palette, int palettes);
    void unlock();
    void leave();
    // One of its steps; true when it is over
    bool fade(int steps, bool to_black);

    const ScreenTools& tools_;
    After what_;
    State state_ = State::open;
    int time_ = 0;
    std::vector<Note> notes_;  // that are still to be shown
    std::shared_ptr<NoteCaller> waiting_;
    std::unique_ptr<Companion> points_;
};

}  // namespace game
