#include "Backends/Renderer/Software/ExactRenderer.hpp"

#include <algorithm>

namespace renderers {
namespace {

constexpr int no_colour = -1;
constexpr unsigned sprite_layer = 4;
constexpr unsigned backdrop_layer = 5;

using Line = std::array<int, screen_width>;

struct SpriteLine {
    Line colour;
    std::array<std::uint8_t, screen_width> priority;
    std::array<bool, screen_width> see_through;
    std::array<bool, screen_width> window;
};

int tile_pixel(std::span<const std::uint8_t> tiles, std::size_t start, TileDepth depth, int x, int y) {
    if (depth == TileDepth::all_colours) {
        const std::size_t at = start + static_cast<std::size_t>(y * 8 + x);
        return at < tiles.size() ? tiles[at] : 0;
    }
    const std::size_t at = start + static_cast<std::size_t>(y * 4 + x / 2);
    if (at >= tiles.size()) return 0;
    return (x & 1) != 0 ? tiles[at] >> 4 : tiles[at] & 15;
}

void draw_tiles(const Frame& picture, const Background& background, int line, Line& out) {
    const int step = background.mosaic ? picture.background_mosaic_x : 1;
    const int screen_y = background.mosaic ? line - line % picture.background_mosaic_y : line;
    const int y = (screen_y + background.scroll_y) & (background.height * 8 - 1);
    const std::size_t tile_size = background.depth == TileDepth::all_colours ? 64 : 32;
    for (int screen_x = 0; screen_x < screen_width; ++screen_x) {
        const int x = (screen_x - screen_x % step + background.scroll_x) & (background.width * 8 - 1);
        const int column = x / 8;
        const int row = y / 8;
        const int block = column / 32 + row / 32 * (background.width / 32);
        const std::size_t at = static_cast<std::size_t>((block * 1024 + row % 32 * 32 + column % 32) * 2);
        const int cell = at + 1 < background.map.size() ? background.map[at] | background.map[at + 1] << 8 : 0;
        const int in_x = (cell & 0x400) != 0 ? 7 - x % 8 : x % 8;
        const int in_y = (cell & 0x800) != 0 ? 7 - y % 8 : y % 8;
        const int pixel = tile_pixel(background.tiles, static_cast<std::size_t>(cell & 0x3ff) * tile_size, background.depth, in_x, in_y);
        const int palette = background.depth == TileDepth::all_colours ? 0 : (cell >> 12) * 16;
        out[static_cast<std::size_t>(screen_x)] =
            pixel == 0 ? no_colour : picture.background_colours[static_cast<std::size_t>(palette + pixel)];
    }
}

void draw_turned(const Frame& picture, const Background& background, Line& out) {
    const int step = background.mosaic ? picture.background_mosaic_x : 1;
    const int size_x = background.width * 8;
    const int size_y = background.height * 8;
    for (int screen_x = 0; screen_x < screen_width; ++screen_x) {
        const int steps = screen_x - screen_x % step;
        int x = (background.turn.x + steps * background.turn.step_x) >> 8;
        int y = (background.turn.y + steps * background.turn.step_y) >> 8;
        int& colour = out[static_cast<std::size_t>(screen_x)];
        colour = no_colour;
        if (background.repeats) {
            x &= size_x - 1;
            y &= size_y - 1;
        } else if (x < 0 || y < 0 || x >= size_x || y >= size_y) {
            continue;
        }
        const std::size_t at = static_cast<std::size_t>(y / 8 * background.width + x / 8);
        const std::size_t tile = at < background.map.size() ? background.map[at] : 0;
        const int pixel = tile_pixel(background.tiles, tile * 64, TileDepth::all_colours, x % 8, y % 8);
        if (pixel != 0) colour = picture.background_colours[static_cast<std::size_t>(pixel)];
    }
}

void draw_sprite(const Frame& picture, const Sprite& sprite, int line, SpriteLine& out) {
    const int area_width = sprite.double_area ? sprite.width * 2 : sprite.width;
    const int area_height = sprite.double_area ? sprite.height * 2 : sprite.height;
    if (line < sprite.y || line >= sprite.y + area_height) return;
    int in_area = line - sprite.y;
    if (sprite.mosaic) in_area = std::max(0, line - line % picture.sprite_mosaic_y - sprite.y);
    const bool all_colours = sprite.depth == TileDepth::all_colours;
    const int tile_step = all_colours ? 2 : 1;
    const int row_step = picture.sprite_tiles_in_rows ? sprite.width / 8 * tile_step : 32;

    for (int column = 0; column < area_width; ++column) {
        const int screen_x = sprite.x + column;
        if (screen_x < 0 || screen_x >= screen_width) continue;
        int from = column;
        if (sprite.mosaic) from = std::clamp(screen_x - screen_x % picture.sprite_mosaic_x - sprite.x, 0, area_width - 1);
        int x = from;
        int y = in_area;
        if (sprite.turned) {
            const int dx = from - area_width / 2;
            const int dy = in_area - area_height / 2;
            x = ((sprite.matrix[0] * dx + sprite.matrix[1] * dy) >> 8) + sprite.width / 2;
            y = ((sprite.matrix[2] * dx + sprite.matrix[3] * dy) >> 8) + sprite.height / 2;
            if (x < 0 || y < 0 || x >= sprite.width || y >= sprite.height) continue;
        } else {
            if (sprite.mirrored) x = sprite.width - 1 - x;
            if (sprite.upside_down) y = sprite.height - 1 - y;
        }
        const int tile = (sprite.tile + y / 8 * row_step + x / 8 * tile_step) & 0x3ff;
        const int pixel = tile_pixel(picture.sprite_tiles, static_cast<std::size_t>(tile) * 32, sprite.depth, x % 8, y % 8);
        const auto at = static_cast<std::size_t>(screen_x);
        if (sprite.kind == Sprite::Kind::window) {
            if (pixel != 0) out.window[at] = true;
            continue;
        }
        if (out.colour[at] != no_colour && out.priority[at] <= sprite.priority) continue;
        if (pixel != 0) {
            out.colour[at] = picture.sprite_colours[static_cast<std::size_t>((all_colours ? 0 : sprite.palette * 16) + pixel)];
            out.see_through[at] = sprite.kind == Sprite::Kind::see_through;
        }
        // The original hardware gives the priority of a sprite behind also to a pixel in front of it that is empty there.
        if (pixel != 0 || out.colour[at] != no_colour) out.priority[at] = static_cast<std::uint8_t>(sprite.priority);
    }
}

bool inside(const Window& window, int x, int y) {
    const bool across = window.left <= window.right ? x >= window.left && x < window.right : x >= window.left || x < window.right;
    const bool down = window.top <= window.bottom ? y >= window.top && y < window.bottom : y >= window.top || y < window.bottom;
    return across && down;
}

Colour change(int above, int below, int above_part, int below_part) {
    int result = 0;
    for (int shift = 0; shift < 15; shift += 5) {
        const int sum = ((above >> shift & 31) * above_part + (below >> shift & 31) * below_part) >> 4;
        result |= std::min(sum, 31) << shift;
    }
    return static_cast<Colour>(result);
}

Colour towards(int colour, int goal, int strength) {
    int result = 0;
    for (int shift = 0; shift < 15; shift += 5) {
        const int part = colour >> shift & 31;
        result |= (goal == 0 ? part - (part * strength >> 4) : part + ((31 - part) * strength >> 4)) << shift;
    }
    return static_cast<Colour>(result);
}

struct Rules {
    unsigned layers = Layers::all;
    bool effects = true;
};

Rules rules_at(const Frame& picture, bool in_sprite_window, int x, int y) {
    if (!picture.windows[0].active && !picture.windows[1].active && !picture.sprite_window) return {};
    for (const Window& window : picture.windows)
        if (window.active && inside(window, x, y)) return {window.layers, window.effects};
    if (picture.sprite_window && in_sprite_window) return {picture.sprite_window_layers, picture.sprite_window_effects};
    return {picture.outside_layers, picture.outside_effects};
}

}  // namespace

void draw_exact_line(const Frame& picture, int y, std::span<Colour> out) {
    if (picture.blank) {
        std::ranges::fill(out, Colour{0x7fff});
        return;
    }
    std::array<Line, 4> backgrounds;
    std::array<unsigned, 4> order{};
    std::size_t count = 0;
    for (int priority = 0; priority < 4; ++priority)
        for (unsigned number = 0; number < 4; ++number)
            if (picture.backgrounds[number].visible && picture.backgrounds[number].priority == priority) order[count++] = number;
    for (std::size_t i = 0; i < count; ++i) {
        const Background& background = picture.backgrounds[order[i]];
        if (background.kind == Background::Kind::tiles)
            draw_tiles(picture, background, y, backgrounds[order[i]]);
        else
            draw_turned(picture, background, backgrounds[order[i]]);
    }

    SpriteLine sprites;
    sprites.colour.fill(no_colour);
    sprites.priority.fill(4);
    sprites.see_through.fill(false);
    sprites.window.fill(false);
    if (picture.sprites_visible)
        for (const Sprite& sprite : picture.sprites) draw_sprite(picture, sprite, y, sprites);

    for (int x = 0; x < screen_width; ++x) {
        const auto at = static_cast<std::size_t>(x);
        const Rules rules = rules_at(picture, sprites.window[at], x, y);
        std::array<int, 2> colour{picture.background_colours[0], picture.background_colours[0]};
        std::array<unsigned, 2> layer{backdrop_layer, backdrop_layer};
        std::size_t found = 0;
        const auto add = [&](int new_colour, unsigned new_layer) {
            if (found < 2) {
                colour[found] = new_colour;
                layer[found] = new_layer;
                ++found;
            }
        };
        bool sprite_waits = sprites.colour[at] != no_colour && (rules.layers & Layers::sprites) != 0;
        for (std::size_t i = 0; i < count && found < 2; ++i) {
            const unsigned number = order[i];
            if (sprite_waits && sprites.priority[at] <= picture.backgrounds[number].priority) {
                add(sprites.colour[at], sprite_layer);
                sprite_waits = false;
            }
            if ((rules.layers >> number & 1) != 0 && backgrounds[number][at] != no_colour) add(backgrounds[number][at], number);
        }
        if (sprite_waits) add(sprites.colour[at], sprite_layer);

        const Blending& blending = picture.blending;
        const bool below = (blending.below >> layer[1] & 1) != 0;
        const bool above = (blending.above >> layer[0] & 1) != 0;
        int result = colour[0];
        if (layer[0] == sprite_layer && sprites.see_through[at] && below)
            result = change(colour[0], colour[1], blending.above_part, blending.below_part);
        else if (rules.effects && above) {
            if (blending.kind == Blending::Kind::mix && below)
                result = change(colour[0], colour[1], blending.above_part, blending.below_part);
            else if (blending.kind == Blending::Kind::brighter)
                result = towards(colour[0], 31, blending.strength);
            else if (blending.kind == Blending::Kind::darker)
                result = towards(colour[0], 0, blending.strength);
        }
        out[at] = static_cast<Colour>(result);
    }
}

void draw_exact(FrameSource& source, Pixels& out) {
    for (int y = 0; y < screen_height; ++y)
        draw_exact_line(source.line(y), y, std::span(out).subspan(static_cast<std::size_t>(y * screen_width), screen_width));
}

}  // namespace renderers
