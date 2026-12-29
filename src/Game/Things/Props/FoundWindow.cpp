#include "Game/Things/Props/FoundWindow.hpp"

#include "Game/Things/PlacedThing.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {
namespace {

constexpr int background = 0;
constexpr int first_tile = 0x273;
constexpr int first_colour = 13 * engine::Picture::row_of_colours;

}  // namespace

FoundWindow::FoundWindow(Surroundings& around, const PlacedState& thing, const ThingPlace& what, std::shared_ptr<bool> open)
    : around_(around), picture_(around.tools().assets.picture("status/found")), thing_(around.name_of(thing)), what_(what), open_(std::move(open)) {
    picture_.move_tiles(first_tile);
}

FoundWindow::~FoundWindow() {
    if (*open_) close();
}

void FoundWindow::begin() {
    constexpr int tile_size = 32;
    around_.level().flags.stop_most = around_.level().flags.nobody_moves = true;
    engine::Display& display = around_.tools().display;
    if (!around_.shows_hits()) display.wipe_rows(background, 4, 7);
    around_.tools().palettes.load_background(picture_.colours, first_colour);
    display.load_tiles(background, picture_.tiles, first_tile * tile_size);
    // Nothing else that this step wanted to draw comes
    display.forget_new_calls();
    display.call_in_blank([&display, picture = picture_] { display.show_rows(picture, background, 0, picture.height, 11, 6); });
}

bool FoundWindow::has_arrived() {
    const ThingState* const thing = around_.find(thing_);
    return thing == nullptr || static_cast<const PlacedState*>(thing)->more().own_29;
}

void FoundWindow::give_points() {
    const int points = what_.extra[2] | what_.extra[3] << 8;
    const ThingState* const thing = around_.find(thing_);
    if (thing == nullptr || points == 0) return;
    around_.player().points += points;
    around_.show_won(*thing, {}, static_cast<std::int16_t>(points), true);
}

void FoundWindow::close() {
    *open_ = false;
    around_.level().flags.stop_most = around_.level().flags.nobody_moves = false;
    around_.draw_status_again();
    around_.player().held = held_;
}

bool FoundWindow::step(const Input& input) {
    constexpr int sound_comes = 30;
    constexpr int can_be_closed = 36;
    constexpr int longest = 120;
    held_ = input.held.bits() & Actions::of_the_original;
    if (const ThingState* const thing = around_.find(thing_); thing != nullptr && thing->flags.gone) thing_ = ThingName::nobody;
    around_.level().flags.stop_most = true;
    if (steps_ == sound_comes) {
        around_.play(110);
        give_points();
    }
    if (!has_arrived()) return true;
    if (steps_ <= can_be_closed || !(input.pressed.has(Action::confirm) || steps_ > longest)) {
        ++steps_;
        return true;
    }
    close();
    if (what_.kind != static_cast<int>(PlacedKind::new_thing)) around_.make_player_stronger(static_cast<PlacedKind>(what_.kind));
    return false;
}

}  // namespace game
