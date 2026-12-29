#include "Backends/Renderer/Software/SpriteLine.hpp"

#include "Engine/Renderer/Frame/TileRows.hpp"

#include <algorithm>

namespace renderers::quick {
namespace {

int area_width(const Sprite& sprite) { return sprite.double_area ? sprite.width * 2 : sprite.width; }
int area_height(const Sprite& sprite) { return sprite.double_area ? sprite.height * 2 : sprite.height; }

int tile_step(const Sprite& sprite) { return sprite.depth == TileDepth::all_colours ? 2 : 1; }
int row_step(const Frame& picture, const Sprite& sprite) { return picture.sprite_tiles_in_rows ? sprite.width / 8 * tile_step(sprite) : 32; }

}  // namespace

void SpriteLine::begin(const Frame& picture) {
    places_.clear();
    for (const Sprite& sprite : picture.sprites) {
        if (sprite.kind == Sprite::Kind::window || sprite.x >= screen_width || sprite.x + area_width(sprite) <= 0) continue;
        places_.push_back({static_cast<std::int16_t>(sprite.y), static_cast<std::int16_t>(sprite.y + area_height(sprite)), &sprite});
    }
}

[[gnu::always_inline]] inline void SpriteLine::put(int x, unsigned pixel, unsigned code, int priority) {
    const auto at = static_cast<std::size_t>(x);
    if (codes_[at] != 0 && priorities_[at] <= priority) return;
    if (pixel != 0) codes_[at] = static_cast<Code>(code + pixel);
    // The original hardware gives the priority of a sprite behind also to a pixel in front of it that is empty there
    if (codes_[at] != 0) priorities_[at] = static_cast<std::uint8_t>(priority);
}

void SpriteLine::pass_empty(int from, int to, int priority) {
    for (int x = std::max(from, used_.from); x < std::min(to, used_.to); ++x) put(x, 0, 0, priority);
}

void SpriteLine::make(const Frame& picture, int y) {
    std::fill(codes_.begin() + used_.from, codes_.begin() + used_.to, Code{0});
    used_ = {0, 0};
    used_priorities_ = 0;
    any_see_through_ = false;
    if (!picture.sprites_visible) return;
    for (const Place& place : places_) {
        if (y < place.top || y >= place.bottom) continue;
        const Sprite& sprite = *place.sprite;
        const int in_y = y - place.top;
        if (sprite.turned)
            add_turned(picture, sprite, in_y);
        else if (sprite.depth == TileDepth::all_colours)
            add<TileDepth::all_colours>(picture, sprite, in_y);
        else
            add<TileDepth::sixteen_colours>(picture, sprite, in_y);
        const Range seen{std::max(sprite.x, 0), std::min(sprite.x + area_width(sprite), screen_width)};
        used_ = used_.to == 0 ? seen : Range{std::min(used_.from, seen.from), std::max(used_.to, seen.to)};
        used_priorities_ |= 1u << sprite.priority;
        any_see_through_ = any_see_through_ || sprite.kind == Sprite::Kind::see_through;
    }
}

namespace {

unsigned first_code(const Sprite& sprite) {
    return code_of(sprite_layer, sprite_colours) + (sprite.kind == Sprite::Kind::see_through ? see_through : 0u) +
           (sprite.depth == TileDepth::all_colours ? 0u : static_cast<unsigned>(sprite.palette) * 16);
}

}  // namespace

template <TileDepth depth>
void SpriteLine::add(const Frame& picture, const Sprite& sprite, int in_y) {
    using Row = TileRow<depth>;
    const int y = sprite.upside_down ? sprite.height - 1 - in_y : in_y;
    const int step = sprite.mirrored ? -tile_step(sprite) : tile_step(sprite);
    int tile = sprite.tile + (y >> 3) * row_step(picture, sprite) + (sprite.mirrored ? (sprite.width / 8 - 1) * tile_step(sprite) : 0);
    const unsigned code = first_code(sprite);
    for (int x = sprite.x; x < sprite.x + sprite.width; x += 8, tile += step) {
        if (x <= -8 || x >= screen_width) continue;
        const Row row(picture.sprite_tiles, static_cast<std::size_t>(tile & 0x3ff) * 32 + static_cast<std::size_t>(y & 7) * Row::size);
        const int from = std::max(-x, 0);
        const int to = std::min(screen_width - x, 8);
        if (row.empty()) {
            pass_empty(x + from, x + to, sprite.priority);
            continue;
        }
        const auto put_one = [&](int in_x, unsigned pixel) { put(x + in_x, pixel, code, sprite.priority); };
        if (used_.from < x + to && x + from < used_.to)
            row.for_each(sprite.mirrored, from, to, put_one);  // an empty pixel matters where another sprite is already
        else if (from == 0 && to == 8)
            row.for_all(sprite.mirrored, put_one);
        else
            row.for_some(sprite.mirrored, from, to, put_one);
    }
}

void SpriteLine::add_turned(const Frame& picture, const Sprite& sprite, int in_area) {
    const int width = area_width(sprite);
    const int dy = in_area - area_height(sprite) / 2;
    const int from = std::max(0, -sprite.x);
    const int to = std::min(width, screen_width - sprite.x);
    int place_x = sprite.matrix[0] * (from - width / 2) + sprite.matrix[1] * dy;
    int place_y = sprite.matrix[2] * (from - width / 2) + sprite.matrix[3] * dy;
    const int in_row = tile_step(sprite);
    const int in_column = row_step(picture, sprite);
    const bool all_colours = sprite.depth == TileDepth::all_colours;
    const unsigned code = first_code(sprite);
    for (int column = from; column < to; ++column, place_x += sprite.matrix[0], place_y += sprite.matrix[2]) {
        const int x = (place_x >> 8) + sprite.width / 2;
        const int y = (place_y >> 8) + sprite.height / 2;
        if (x < 0 || y < 0 || x >= sprite.width || y >= sprite.height) continue;
        const auto tile = static_cast<std::size_t>((sprite.tile + (y >> 3) * in_column + (x >> 3) * in_row) & 0x3ff) * 32;
        const std::size_t at = tile + static_cast<std::size_t>(all_colours ? (y & 7) * 8 + (x & 7) : (y & 7) * 4 + (x & 7) / 2);
        unsigned pixel = at < picture.sprite_tiles.size() ? picture.sprite_tiles[at] : 0;
        if (!all_colours) pixel = (x & 1) != 0 ? pixel >> 4 : pixel & 15;
        put(sprite.x + column, pixel, code, sprite.priority);
    }
}

template <class Pixel>
void SpriteLine::paint(int priority, Range range, LayerLine<Pixel>& out) const {
    if ((used_priorities_ >> priority & 1) == 0) return;
    const int to = std::min(range.to, used_.to);
    for (int x = std::max(range.from, used_.from); x < to; ++x) {
        const auto at = static_cast<std::size_t>(x);
        if (codes_[at] != 0 && priorities_[at] == priority) quick::paint(out[at], codes_[at]);
    }
}

template void SpriteLine::paint(int, Range, LayerLine<Front>&) const;
template void SpriteLine::paint(int, Range, LayerLine<FrontAndBehind>&) const;

}  // namespace renderers::quick
