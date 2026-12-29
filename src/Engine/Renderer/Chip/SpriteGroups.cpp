#include "Engine/Renderer/Chip/SpriteGroups.hpp"

#include "Engine/Renderer/Frame/TileRows.hpp"

#include <algorithm>
#include <bit>
#include <utility>

namespace renderers::chip {
namespace {

using quick::four_bytes;

constexpr int in_row = 32;
constexpr std::size_t tile_size = 32;
constexpr int own_side = 128;  // the largest sprite, and around it a border of empty pixels
constexpr std::size_t own_words = own_side * own_side / 2 / 4;

// Four tiles share a block of the texture
std::size_t place_in(int column, int row, int blocks_in_row) { return static_cast<std::size_t>((row * blocks_in_row + column / 4) * 32 + column % 4); }

void copy_tile(const std::uint8_t* from, std::uint32_t* to) {
    constexpr int next = 4;  // words to the next row
    for (int y = 0; y < 8; ++y, from += 4, to += next) *to = four_bytes(from);
}

int row_step(const Frame& picture, const Sprite& sprite) { return picture.sprite_tiles_in_rows ? sprite.width / 8 : in_row; }

template <class Distance>
int cut_once(const std::array<TurnedCorner, 8>& from, int count, std::array<TurnedCorner, 8>& to, Distance distance) {
    int left = 0;
    for (int i = 0; i < count; ++i) {
        const TurnedCorner& a = from[static_cast<std::size_t>(i)];
        const TurnedCorner& b = from[static_cast<std::size_t>((i + 1) % count)];
        const float at_a = distance(a);
        const float at_b = distance(b);
        if (at_a >= 0 && left < 8) to[static_cast<std::size_t>(left++)] = a;
        if ((at_a >= 0) == (at_b >= 0) || left == 8) continue;
        const float part = at_a / (at_a - at_b);
        const auto between = [part](float one, float other) { return one + (other - one) * part; };
        to[static_cast<std::size_t>(left++)] = {between(a.u, b.u), between(a.v, b.v), between(a.x, b.x), between(a.y, b.y), a.depth};
    }
    return left;
}

}  // namespace

// The first four corners are those of a rectangle
int cut(std::array<TurnedCorner, 8>& corners, const Rect& area) {
    int count = 4;
    std::array<TurnedCorner, 8> other{};
    const auto by = [&](auto distance) {
        if (count != 0) count = cut_once(corners, count, other, distance);
        corners = other;
    };
    by([&](const TurnedCorner& c) { return c.x - static_cast<float>(area.left); });
    by([&](const TurnedCorner& c) { return static_cast<float>(area.right) - c.x; });
    by([&](const TurnedCorner& c) { return c.y - static_cast<float>(area.top); });
    by([&](const TurnedCorner& c) { return static_cast<float>(area.bottom) - c.y; });
    return count;
}

void SpriteGroups::notice_changes(const PictureMemory& memory) {
    // The tiles of the sprites are the last ones
    const std::size_t behind = memory.changed.size() - old_.size();
    for (std::size_t i = 0; i < old_.size(); ++i) old_[i] |= memory.changed[behind + i];
}

void SpriteGroups::draw_tiles(const Frame& picture) {
    for (std::size_t word = 0; word < old_.size(); ++word)
        for (std::uint32_t old = std::exchange(old_[word], 0); old != 0; old &= old - 1) {
            const int tile = static_cast<int>(word) * 32 + std::countr_zero(old);
            copy_tile(picture.sprite_tiles.data() + static_cast<std::size_t>(tile) * tile_size, sheet_.data() + place_in(tile % in_row, tile / in_row, in_row / 4));
        }
}

std::span<const SpriteGroup> SpriteGroups::arrange(Canvas& canvas, const Frame& picture) {
    if (sheet_.empty()) {
        const auto words = [&](std::size_t count) { return std::span(reinterpret_cast<std::uint32_t*>(canvas.memory(count * 4).data()), count); };
        sheet_ = words(tiles_ * tile_size / 4);
        own_ = words(own_words * most_turned);
        corners_ = {reinterpret_cast<Corner*>(canvas.memory(most_corners * sizeof(Corner)).data()), most_corners};
    }
    draw_tiles(picture);
    groups_.clear();
    corners_used_ = 0;
    turned_used_ = 0;
    any_see_through_ = false;
    depth_ = 0;
    for (int priority = 3; priority >= 0; --priority)
        for (std::size_t i = picture.sprites.size(); i-- > 0;) {
            const Sprite& sprite = picture.sprites[i];
            if (sprite.priority != priority || sprite.kind == Sprite::Kind::window) continue;
            add_pulled_forward(picture, i);
            add(picture, sprite, priority, {});
        }
    return groups_;
}

// The original hardware gives the priority of a sprite also to those before it in the list that lie further behind, wherever the sprite has an empty pixel.
// So these are drawn again there.
void SpriteGroups::add_pulled_forward(const Frame& picture, std::size_t by) {
    const Sprite& front = picture.sprites[by];
    if (front.turned) return;
    const Rect box{std::max(front.x, 0), std::max(front.y, 0), std::min(front.x + front.width, screen_width), std::min(front.y + front.height, screen_height)};
    for (int priority = 3; priority > front.priority; --priority)
        for (std::size_t i = by; i-- > 0;)
            if (picture.sprites[i].priority == priority && picture.sprites[i].kind != Sprite::Kind::window) add(picture, picture.sprites[i], front.priority, box);
}

void SpriteGroups::add(const Frame& picture, const Sprite& sprite, int priority, const Rect& area) {
    const int right = sprite.x + (sprite.double_area ? sprite.width * 2 : sprite.width);
    const int bottom = sprite.y + (sprite.double_area ? sprite.height * 2 : sprite.height);
    if (sprite.x >= area.right || sprite.y >= area.bottom || right <= area.left || bottom <= area.top) return;
    any_see_through_ = any_see_through_ || sprite.kind == Sprite::Kind::see_through;
    ++depth_;
    if (sprite.turned)
        add_turned(picture, sprite, priority, area);
    else
        add_straight(picture, sprite, priority, area);
}

void SpriteGroups::add_straight(const Frame& picture, const Sprite& sprite, int priority, const Rect& area) {
    const std::size_t first = corners_used_;
    const int columns = sprite.width / 8;
    const int rows = sprite.height / 8;
    const int step = row_step(picture, sprite);
    // The tiles lie in the sheet as they lie on the screen, or row by row, some of them around its edge
    const bool as_one = step == in_row && sprite.tile % in_row + columns <= in_row && sprite.tile / in_row + rows <= in_row;
    if (as_one)
        add_run(sprite, sprite.tile, 0, 0, columns, rows, area);
    else
        for (int row = 0; row < rows; ++row)
            for (int from = 0; from < columns;) {
                const int tile = (sprite.tile + row * step + from) % tiles_;
                const int count = std::min(columns - from, in_row - tile % in_row);
                add_run(sprite, tile, row, from, count, 1, area);
                from += count;
            }
    const auto corners = std::span<const Corner>(corners_).subspan(first, corners_used_ - first);
    const bool see_through = sprite.kind == Sprite::Kind::see_through;
    if (!groups_.empty()) {
        SpriteGroup& last = groups_.back();
        if (last.priority == priority && last.palette == sprite.palette && last.see_through == see_through && last.turned_corners == 0) {
            last.corners = {last.corners.data(), last.corners.size() + corners.size()};
            last.top = std::min(last.top, sprite.y);
            last.bottom = std::max(last.bottom, sprite.y + sprite.height);
            return;
        }
    }
    constexpr int side = in_row * 8;
    groups_.push_back({.priority = priority, .palette = sprite.palette, .see_through = see_through, .top = sprite.y, .bottom = sprite.y + sprite.height,
                       .texture = {.pixels = reinterpret_cast<const std::uint8_t*>(sheet_.data()), .width = side, .height = side, .row = side, .depth = TileDepth::sixteen_colours},
                       .corners = corners});
}

// `count` tiles of `rows` rows, which lie beside each other in the sheet and in the sprite from this column and row on
void SpriteGroups::add_run(const Sprite& sprite, int tile, int row, int from, int count, int rows, const Rect& area) {
    int left = sprite.x + (sprite.mirrored ? sprite.width - (from + count) * 8 : from * 8);
    int right = left + count * 8;
    int top = sprite.y + (sprite.upside_down ? sprite.height - (row + rows) * 8 : row * 8);
    int bottom = top + rows * 8;
    int u = tile % in_row * 8;
    int v = tile / in_row * 8;
    int u_end = u + count * 8;
    int v_end = v + rows * 8;
    if (sprite.mirrored) std::swap(u, u_end);
    if (sprite.upside_down) std::swap(v, v_end);
    // Not all chips like places outside of the screen
    const auto cut_off = [](int& low, int& high, int& texture, int& texture_end, int from_here, int to_here) {
        const int forward = texture_end > texture ? 1 : -1;
        if (low < from_here) texture += forward * (from_here - low), low = from_here;
        if (high > to_here) texture_end -= forward * (high - to_here), high = to_here;
        return low < high;
    };
    if (!cut_off(left, right, u, u_end, area.left, area.right) || !cut_off(top, bottom, v, v_end, area.top, area.bottom) || corners_used_ + 2 > corners_.size()) return;
    const auto corner = [&](int at_u, int at_v, int x, int y) {
        corners_[corners_used_++] = {static_cast<std::uint16_t>(at_u), static_cast<std::uint16_t>(at_v), static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), depth_};
    };
    corner(u, v, left, top);
    corner(u_end, v_end, right, bottom);
}

void SpriteGroups::add_turned(const Frame& picture, const Sprite& sprite, int priority, const Rect& area) {
    if (turned_used_ == most_turned) return;
    constexpr int blocks_in_row = own_side / in_row;
    constexpr int border = 8;
    // As small as it can be: of an old picture nothing may be left in the border
    const int side = std::max(sprite.width, sprite.height) == 64 ? own_side : 64;
    std::uint32_t* const own = own_.data() + own_words * static_cast<std::size_t>(turned_used_++);
    const int step = row_step(picture, sprite);
    std::fill_n(own, own_words * static_cast<std::size_t>(side) / own_side, 0u);
    for (int row = 0; row < sprite.height / 8; ++row)
        for (int column = 0; column < sprite.width / 8; ++column)
            copy_tile(picture.sprite_tiles.data() + static_cast<std::size_t>((sprite.tile + row * step + column) % tiles_) * tile_size, own + place_in(column + border / 8, row + border / 8, blocks_in_row));

    const int wide = sprite.double_area ? sprite.width * 2 : sprite.width;
    const int high = sprite.double_area ? sprite.height * 2 : sprite.height;
    // Where the middle of a pixel of the screen falls in the sprite; a little more, so that rounding does not reach the pixel before
    constexpr float one = 1.0F / 256;
    constexpr float little = one / 2;
    const auto at = [&](int x, int y) {
        const auto from_middle_x = static_cast<float>(x - wide / 2) - 0.5F;
        const auto from_middle_y = static_cast<float>(y - high / 2) - 0.5F;
        const auto& m = sprite.matrix;
        return TurnedCorner{(static_cast<float>(m[0]) * from_middle_x + static_cast<float>(m[1]) * from_middle_y) * one + static_cast<float>(border + sprite.width / 2) + little,
                            (static_cast<float>(m[2]) * from_middle_x + static_cast<float>(m[3]) * from_middle_y) * one + static_cast<float>(border + sprite.height / 2) + little,
                            static_cast<float>(sprite.x + x), static_cast<float>(sprite.y + y), static_cast<float>(depth_)};
    };
    SpriteGroup group{.priority = priority, .palette = sprite.palette, .see_through = sprite.kind == Sprite::Kind::see_through, .top = sprite.y, .bottom = sprite.y + high,
                      .texture = {.pixels = reinterpret_cast<const std::uint8_t*>(own), .width = side, .height = side, .row = own_side, .depth = TileDepth::sixteen_colours, .begins_again = false}};
    group.turned = {at(0, 0), at(wide, 0), at(wide, high), at(0, high)};
    group.turned_corners = cut(group.turned, area);
    if (group.turned_corners >= 3) groups_.push_back(group);
}

}  // namespace renderers::chip
