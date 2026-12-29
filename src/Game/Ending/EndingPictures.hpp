#pragma once
// The pictures of the ending: memories of the story, one after the other, half seen through in front of the sky.
#include "Game/Screens/Stage.hpp"

#include <string>
#include <vector>

namespace game {

class EndingPictures final : public Screen {
public:
    // `over` becomes true when the last one begins to go
    EndingPictures(const ScreenTools& tools, const engine::Json& list, std::shared_ptr<bool> over);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, load, come, stay, go, pause, end };

    struct Entry {
        std::string picture;
        int row;  // of its palettes
        bool mirrored;
        int x;
        int y;
    };

    void load(const Entry& entry);
    void set_strength(int parts);
    void change_to(State state, int steps);

    const ScreenTools& tools_;
    std::vector<Entry> entries_;
    std::shared_ptr<bool> over_;
    std::size_t number_ = 0;
    State state_ = State::start;
    int steps_left_ = 0;
    int strength_ = 0;  // in 1/256 of a sixteenth
};

}  // namespace game
