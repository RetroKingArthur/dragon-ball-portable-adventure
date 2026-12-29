#include "Game/Scenes/TextBox.hpp"

namespace game {
namespace {

constexpr const char* box_picture = "031";
constexpr int colours_of_box = 240;  // the last sixteen

}  // namespace

TextBox::TextBox(const ScreenTools& tools, const SceneClock& clock, int book, std::uint32_t tiles, Mark mark, int higher)
    : tools_(tools), clock_(clock), higher_(higher), book_(book), letter_tiles_(tiles + mark_size) {
    const auto colours = tools_.assets.picture(box_picture).colours;
    colours_.assign(colours.begin() + colours_of_box, colours.end());
    mark_.animation = {165, 0};
    mark_.palette = 15;
    mark_.place = tiles;
    if (mark == Mark::loads) tools_.animator.step(mark_);
}

void TextBox::open(int end) {
    box_ = tools_.stage.open(std::make_unique<ScenePicture>(tools_.assets, tools_.display, scene_for_picture(clock_, nullptr),
                                                            ScenePicture::Look{.picture = box_picture,
                                                                               .background = background,
                                                                               .place = {.tiles = 0, .map = 6, .priority = 0},
                                                                               .columns = 32,
                                                                               .rows = 8,
                                                                               .coming = {},
                                                                               .going = {},
                                                                               .end = end}));
    tools_.display.scroll(background, 0, usual_place_);
    load_colours();
}

void TextBox::load_colours() { tools_.palettes.load_background(colours_, colours_of_box); }

void TextBox::wait_below() { place_at(below); }

bool TextBox::move_in(int speed) {
    const bool arrived = y_ + speed > usual_place_;
    place_at(arrived ? usual_place_ : y_ + speed);
    return arrived;
}

bool TextBox::move_out(int speed) {
    const bool gone = y_ - speed < below;
    place_at(gone ? below : y_ - speed);
    return gone;
}

void TextBox::place_at(int y) {
    y_ = y;
    tools_.display.scroll_y(background, y);
}

void TextBox::begin(int text) {
    const TextPlace last_letter = text_.last_letter;
    text_ = tools_.texts.open(book_, text, letter_tiles_);
    text_.last_letter = last_letter;
    text_.move_to({Dialog::usual_corner.x, static_cast<std::int16_t>(Dialog::usual_corner.y - higher_)});
}

void TextBox::draw(bool with_mark) {
    constexpr int mark_x = 226;
    constexpr int mark_y = 148;
    tools_.texts.draw(text_);
    if (!with_mark || !text_.waiting || text_.letters == 0) return;
    mark_.x = mark_x;
    mark_.y = static_cast<std::int16_t>(mark_y - higher_);
    tools_.animator.step(mark_);
    tools_.sprites.show(mark_);
}

}  // namespace game
