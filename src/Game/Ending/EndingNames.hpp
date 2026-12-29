#pragma once
// The names of all who made the game, page by page at the lower edge of the screen. The last page stays.
#include "Game/Screens/Stage.hpp"

#include <array>
#include <vector>

namespace game {

class EndingNames final : public Screen {
public:
    // `list`: pictures with several pages each
    EndingNames(const ScreenTools& tools, const engine::Json& list);
    ~EndingNames() override;

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, wait, begin_page, come, stay, go, change_page, last_page };
    static constexpr std::size_t colours = 16;
    using Greys = std::array<int, colours>;  // in 1/256

    void change_to(State state, int steps);
    void show_colours();
    void load_next_tiles();
    void turn_page();
    bool last_picture() const { return number_ + 1 == pictures_.size(); }
    bool last_page_of_picture() const;

    const ScreenTools& tools_;
    std::vector<engine::Picture> pictures_;
    std::array<engine::Colour, colours> goal_{};
    Greys now_{};
    std::size_t number_ = 0;
    int page_ = 0;
    int loaded_ = 0;  // pieces of the next picture's tiles
    State state_ = State::start;
    int steps_left_ = 0;
    int steps_to_stay_ = 0;  // of each page
};

}  // namespace game
