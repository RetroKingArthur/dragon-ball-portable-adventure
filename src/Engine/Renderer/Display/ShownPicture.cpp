#include "Engine/Renderer/Display/ShownPicture.hpp"

#include <algorithm>

namespace engine {
namespace {

using renderers::Background;
using renderers::Blending;
using renderers::Sprite;
using renderers::TileDepth;

}  // namespace

void ShownPicture::reset() {
    constexpr ScreenSetup::Turned straight{.x_by_pixel = 256, .y_by_line = 256};
    setup_ = {.shown = {.blank = true}, .turned = {straight, straight}};
    memory_ = {};
    changed_.fill(~0u);
    squares_ = 1;
    end_lines();
}

void ShownPicture::load(std::span<const std::uint8_t> from, std::uint32_t to) {
    // What found no room for its tiles is loaded to a place outside of the memory, and gets lost
    if (from.empty() || to >= memory_.pictures.size() || from.size() > memory_.pictures.size() - to) return;
    std::ranges::copy(from, std::span(memory_.pictures).subspan(to, from.size()).begin());
    mark_changed(to, static_cast<std::uint32_t>(from.size()));
}

void ShownPicture::mark_changed(std::uint32_t from, std::uint32_t size) {
    constexpr std::uint32_t part = renderers::PictureMemory::part;
    for (std::uint32_t number = from / part; number * part < from + size; ++number) changed_[number / 32] |= 1u << (number % 32);
}

void ShownPicture::fill(std::uint32_t to, std::uint16_t value, std::uint32_t size) {
    for (std::uint32_t i = 0; i < size; i += 2) {
        memory_.pictures.at(to + i) = static_cast<std::uint8_t>(value);
        memory_.pictures.at(to + i + 1) = static_cast<std::uint8_t>(value >> 8);
    }
    mark_changed(to, size);
}

void ShownPicture::load_colours(std::span<const Colour> from, int first) {
    std::ranges::copy(from, memory_.colours.begin() + first);
}

void ShownPicture::show_sprites(const SpriteList& sprites) {
    std::ranges::copy(sprites.pieces(), memory_.pieces.begin());
    std::ranges::copy(sprites.matrices(), memory_.matrices.begin());
    memory_.has_sprites = true;
}

void ShownPicture::begin_lines(const LineValues& values) {
    lines_move_ = values.moves;
    lines_background_ = values.background;
    const auto& table = values.tables[values.current];
    take_line_value(lines_move_, lines_background_, table.front());
    first_line_value_ = table.data();
    line_values_ = table.data() + 1;
}

void ShownPicture::repeat_lines() {
    if (first_line_value_ == nullptr) return;
    take_line_value(lines_move_, lines_background_, *first_line_value_);
    line_values_ = first_line_value_ + 1;
}

void ShownPicture::take_line_value(LineValues::Moves what, int background, std::uint16_t value) {
    const auto low = static_cast<std::uint8_t>(value);
    const auto high = static_cast<std::uint8_t>(value >> 8);
    switch (what) {
    case LineValues::Moves::nothing: break;
    case LineValues::Moves::scroll_x: setup_.scrolls[static_cast<std::size_t>(background)].x = value; break;
    case LineValues::Moves::mix:
        setup_.effect.part_in_front = low;
        setup_.effect.part_behind = high;
        break;
    case LineValues::Moves::window_edges:
        setup_.windows[0].left = high;
        setup_.windows[0].right = low;
        break;
    }
}

const renderers::Frame& ShownPicture::line(int y) {
    if (y == 0) {
        for (std::size_t i = 0; i < turned_.size(); ++i) turned_[i] = {setup_.turned[i].x << 4 >> 4, setup_.turned[i].y << 4 >> 4};  // 28 bits count
        read_sprites();
        describe();
        return picture_;
    }
    if (line_values_ != nullptr) {
        take_line_value(lines_move_, lines_background_, *line_values_++);
        describe_moved();
    }
    for (std::size_t i = 0; i < turned_.size(); ++i) {
        turned_[i][0] += setup_.turned[i].x_by_line;
        turned_[i][1] += setup_.turned[i].y_by_line;
        renderers::Turn& turn = picture_.backgrounds[i + 2].turn;
        turn.x = turned_[i][0];
        turn.y = turned_[i][1];
    }
    return picture_;
}

// Only what the values for each line can change
void ShownPicture::describe_moved() {
    switch (lines_move_) {
    case LineValues::Moves::nothing: break;
    case LineValues::Moves::scroll_x: describe_background(lines_background_); break;
    case LineValues::Moves::mix: describe_effect(); break;
    case LineValues::Moves::window_edges: describe_windows(); break;
    }
}

void ShownPicture::describe() {
    picture_.blank = setup_.shown.blank;
    picture_.sprites_visible = (setup_.shown.layers & ScreenSetup::sprites) != 0;
    picture_.sprite_tiles_in_rows = setup_.shown.tiles_in_rows;
    picture_.sprite_tiles = std::span(memory_.pictures).subspan(ScreenMemory::backgrounds_size);
    picture_.background_colours = {memory_.colours.data(), 256};
    picture_.sprite_colours = {memory_.colours.data() + 256, 256};
    picture_.sprites = sprites_;
    for (int number = 0; number < 4; ++number) describe_background(number);
    describe_windows();
    describe_effect();
}

void ShownPicture::describe_background(int number) {
    const auto index = static_cast<std::size_t>(number);
    const auto memory = std::span<const std::uint8_t>(memory_.pictures).first(ScreenMemory::backgrounds_size);
    const int mode = setup_.shown.mode;
    const ScreenSetup::Background& from = setup_.backgrounds[index];
    Background& background = picture_.backgrounds[index];
    const bool turned = (mode == 1 && number == 2) || (mode == 2 && number >= 2);
    const bool exists = mode == 0 || (mode == 1 && number < 3) || (mode == 2 && number >= 2);
    background.visible = exists && (setup_.shown.layers >> number & 1) != 0;
    background.priority = from.priority;
    background.mosaic = from.squares;
    background.tiles = memory.subspan(from.tiles * ScreenMemory::tiles_size);
    background.map = memory.subspan(from.map * ScreenMemory::map_size);
    if (turned) {
        const ScreenSetup::Turned& turn = setup_.turned[index - 2];
        background.kind = Background::Kind::turned;
        background.width = background.height = from.turned_side();
        background.repeats = from.repeats;
        background.turn = {turned_[index - 2][0], turned_[index - 2][1], turn.x_by_pixel, turn.y_by_pixel};
    } else {
        background.kind = Background::Kind::tiles;
        background.depth = from.all_colours ? TileDepth::all_colours : TileDepth::sixteen_colours;
        background.width = from.wide ? 64 : 32;
        background.height = from.high ? 64 : 32;
        background.scroll_x = setup_.scrolls[index].x & 511;
        background.scroll_y = setup_.scrolls[index].y & 511;
    }
}

void ShownPicture::describe_windows() {
    constexpr unsigned layers = 0x1f;
    for (std::size_t number = 0; number < 2; ++number) {
        const ScreenSetup::Window& from = setup_.windows[number];
        picture_.windows[number] = {.active = setup_.shown.windows[number], .left = from.left, .right = from.right, .top = from.top, .bottom = from.bottom,
                                    .layers = from.seen & layers, .effects = (from.seen & ScreenSetup::effects) != 0};
    }
    picture_.sprite_window = setup_.shown.sprite_window;
    picture_.sprite_window_layers = setup_.seen_in_sprites & layers;
    picture_.sprite_window_effects = (setup_.seen_in_sprites & ScreenSetup::effects) != 0;
    picture_.outside_layers = setup_.seen_outside & layers;
    picture_.outside_effects = (setup_.seen_outside & ScreenSetup::effects) != 0;
}

void ShownPicture::describe_effect() {
    picture_.background_mosaic_x = picture_.background_mosaic_y = squares_;
    const ScreenSetup::Effect& effect = setup_.effect;
    picture_.blending = {.kind = static_cast<Blending::Kind>(effect.kind), .above = effect.front, .below = effect.behind,
                         .above_part = std::min(effect.part_in_front & 31, 16), .below_part = std::min(effect.part_behind & 31, 16), .strength = std::min(effect.strength & 31, 16)};
}

void ShownPicture::read_sprites() {
    static constexpr std::array<std::array<std::array<int, 2>, 4>, 3> sizes{{
        {{{8, 8}, {16, 16}, {32, 32}, {64, 64}}},
        {{{16, 8}, {32, 8}, {32, 16}, {64, 32}}},
        {{{8, 16}, {8, 32}, {16, 32}, {32, 64}}},
    }};
    sprites_.clear();
    for (const SpritePiece& piece : memory_.pieces) {
        if (!piece.shown) continue;
        const auto [width, height] = sizes.at(static_cast<std::size_t>(piece.shape)).at(static_cast<std::size_t>(piece.size));
        const bool twice = piece.turned && piece.double_area;
        renderers::Sprite sprite{.kind = static_cast<renderers::Sprite::Kind>(piece.kind), .x = piece.x, .y = piece.y, .width = width, .height = height, .priority = piece.priority, .tile = piece.tile,
                      .palette = piece.palette, .mirrored = !piece.turned && piece.mirrored, .upside_down = !piece.turned && piece.upside_down, .mosaic = piece.mosaic,
                      .turned = piece.turned, .double_area = twice};
        // Their places go round
        if (sprite.x >= renderers::screen_width) sprite.x -= 512;
        if (sprite.y + (twice ? height * 2 : height) > 256) sprite.y -= 256;
        if (piece.turned) sprite.matrix = memory_.matrices.at(static_cast<std::size_t>(piece.matrix));
        sprites_.push_back(sprite);
    }
}

}  // namespace engine
