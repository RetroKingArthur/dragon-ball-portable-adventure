#include "Game/Ending/EndingNames.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int background = 0;
constexpr int palette = 15;
constexpr int page_rows = 8;
constexpr int page_x = 5;
constexpr int page_y = 12;
constexpr int parts = 256;
constexpr int first_pause = 60;
constexpr int steps_to_come = 20;
constexpr int steps_to_stay = 120;
// The Korean names have more pages. They stay shorter, so that the last one comes before the pictures are over
constexpr int usual_pages = 36;
constexpr int steps_of_many = 85;
constexpr int steps_between = 25;

// They are white on black, so one of the three parts of a colour says enough
int grey_of(engine::Colour colour) { return (colour & 31) * parts; }

}  // namespace

EndingNames::EndingNames(const ScreenTools& tools, const engine::Json& list) : tools_(tools) {
    for (const engine::Json& name : list.list()) {
        // A shorter picture has to cover the longer one before it
        constexpr std::size_t room = 0x6000;
        pictures_.push_back(tools.assets.picture(name.text()));
        pictures_.back().tiles.resize(room);
    }
    int pages = 0;
    for (const engine::Picture& picture : pictures_) pages += picture.height / page_rows;
    steps_to_stay_ = pages > usual_pages ? steps_of_many : steps_to_stay;
    std::copy_n(pictures_.front().colours.begin() + palette * static_cast<int>(colours), colours, goal_.begin());
}

EndingNames::~EndingNames() { tools_.display.show_background(background, false); }

void EndingNames::change_to(State state, int steps) {
    state_ = state;
    steps_left_ = steps;
}

void EndingNames::show_colours() {
    std::array<engine::Colour, colours> shown;
    std::ranges::transform(now_, shown.begin(), [](int grey) { return static_cast<engine::Colour>(grey / parts * 0x421); });
    tools_.palettes.load_background(shown, palette * static_cast<int>(colours));
}

bool EndingNames::last_page_of_picture() const { return page_ + 1 >= pictures_[number_].height / page_rows; }

// While nothing is seen, a piece in each step
void EndingNames::load_next_tiles() {
    constexpr std::size_t piece = 0x1000;
    if (!last_page_of_picture() || last_picture()) return;
    const auto& tiles = pictures_[number_ + 1].tiles;
    const std::size_t first = static_cast<std::size_t>(loaded_) * piece;
    if (first >= tiles.size()) return;
    tools_.display.load_tiles(background, std::span(tiles).subspan(first, std::min(piece, tiles.size() - first)), static_cast<int>(first));
    ++loaded_;
}

void EndingNames::turn_page() {
    if (last_page_of_picture()) {
        ++number_;
        page_ = loaded_ = 0;
    } else {
        ++page_;
    }
}

bool EndingNames::step(const Input&) {
    const bool last_step = --steps_left_ <= 0;
    switch (state_) {
    case State::start:
        show_colours();
        tools_.display.load_tiles(background, pictures_.front().tiles, 0);
        change_to(State::wait, first_pause);
        break;
    case State::wait:
        if (last_step) state_ = State::begin_page;
        break;
    case State::begin_page:
        tools_.display.show_rows(pictures_[number_], background, page_ * page_rows, page_rows, page_x, page_y);
        change_to(State::come, steps_to_come);
        break;
    case State::come:
        for (std::size_t i = 0; i < colours; ++i) now_[i] = last_step ? grey_of(goal_[i]) : now_[i] + grey_of(goal_[i]) / steps_to_come;
        show_colours();
        if (!last_step) break;
        tools_.palettes.load_background(goal_, palette * static_cast<int>(colours));
        if (last_picture() && last_page_of_picture())
            state_ = State::last_page;
        else
            change_to(State::stay, steps_to_stay_);
        break;
    case State::stay:
        if (last_step) change_to(State::go, steps_to_come);
        break;
    case State::go:
        for (std::size_t i = 0; i < colours; ++i) now_[i] = last_step ? 0 : now_[i] - grey_of(goal_[i]) / steps_to_come;
        show_colours();
        if (last_step) change_to(State::change_page, steps_between);
        break;
    case State::change_page:
        load_next_tiles();
        if (!last_step) break;
        turn_page();
        state_ = State::begin_page;
        break;
    case State::last_page: break;
    }
    return true;
}

}  // namespace game
