#include "Engine/Renderer/Chip/ChipRenderer.hpp"

#include "Engine/Renderer/Colours/Colours.hpp"

#include <algorithm>
#include <cstdlib>

namespace renderers::chip {
namespace {

constexpr Colour seen = 0x8000;
constexpr std::size_t most_corners = 16 * 1024;
constexpr unsigned sprites_number = 4;

bool fades(const Blending& blending) { return blending.kind == Blending::Kind::brighter || blending.kind == Blending::Kind::darker; }

Colour faded(const Blending& blending, Colour colour) {
    const auto strength = static_cast<std::uint32_t>(blending.strength);
    return blending.kind == Blending::Kind::brighter ? quick::brighter(colour, strength) : quick::darker(colour, strength);
}

bool is_turned(const Background& background) { return background.kind == Background::Kind::turned; }

}  // namespace

bool ChipRenderer::can_draw(const Frame& first) {
    if (first.blank) return true;
    if (first.sprite_window) return false;
    for (const Background& background : first.backgrounds) {
        if (!background.visible) continue;
        if (background.mosaic && (first.background_mosaic_x > 1 || first.background_mosaic_y > 1)) return false;
        const int most = TilePage::has_border(background) ? TilePage::most_cells / 2 : TilePage::most_cells;
        if (background.width > most || background.height > most) return false;
    }
    if (first.sprite_mosaic_x > 1 || first.sprite_mosaic_y > 1) return false;
    return std::ranges::count_if(first.sprites, &Sprite::turned) <= SpriteGroups::most_turned &&
           std::ranges::all_of(first.sprites, [](const Sprite& sprite) { return sprite.depth == TileDepth::sixteen_colours; });
}

void ChipRenderer::draw(const Frame& first, FrameSource& rest) {
    const std::span<const Strip> strips = strips_.read(first, rest);
    canvas_.begin();
    const PictureMemory memory = rest.tile_memory();
    for (TilePage& page : pages_) page.notice_changes(memory);
    sprites_.notice_changes(memory);
    std::ranges::fill(memory.changed, 0);
    if (first.blank) {
        constexpr Colour white = 0x7fff;
        canvas_.set_area({});
        canvas_.fill(white, false);
        canvas_.end();
        return;
    }
    if (corners_.empty()) corners_ = {reinterpret_cast<Corner*>(canvas_.memory(most_corners * sizeof(Corner)).data()), most_corners};
    corners_used_ = 0;
    prepare_palettes(first);
    prepare_pages(first, strips);
    groups_ = first.sprites_visible ? sprites_.arrange(canvas_, first) : std::span<const SpriteGroup>{};
    list_layers(first);
    const Blending& blending = first.blending;
    sprites_apart_ = !groups_.empty() && (sprites_.any_see_through() || (blending.kind == Blending::Kind::mix && (blending.above & Layers::sprites) != 0));
    if (sprites_apart_) canvas_.clear_depth();
    for (const Strip& strip : strips)
        for (const LinePart& part : strip.all_parts()) draw_part(first, strip, part);
    canvas_.end();
}

void ChipRenderer::prepare_palettes(const Frame& picture) {
    constexpr std::size_t size = 256;
    if (backgrounds_.plain.empty()) {
        const auto one = [&] { return std::span(reinterpret_cast<Colour*>(canvas_.memory(size * sizeof(Colour)).data()), size); };
        backgrounds_ = {one(), one()};
        sprites_colours_ = {one(), one()};
    }
    const bool fade = fades(picture.blending);
    const auto prepare = [&](std::span<const Colour> from, const Palettes& to, bool fades_too, std::size_t empty_ones) {
        for (std::size_t i = 0; i < size; ++i) {
            const Colour bit = i % empty_ones == 0 ? 0 : seen;
            const auto colour = static_cast<Colour>(from[i] & ~seen);
            to.plain[i] = colour | bit;
            if (fades_too) to.faded[i] = static_cast<Colour>(faded(picture.blending, colour) & ~seen) | bit;
        }
    };
    constexpr unsigned all_backgrounds = 0xf;
    prepare(picture.background_colours, backgrounds_, fade && (picture.blending.above & all_backgrounds) != 0, size);
    prepare(picture.sprite_colours, sprites_colours_, fade && (picture.blending.above & Layers::sprites) != 0, 16);
}

void ChipRenderer::prepare_pages(const Frame& picture, std::span<const Strip> strips) {
    constexpr int columns = screen_width / 8;
    for (std::size_t number = 0; number < pages_.size(); ++number) {
        const Background& background = picture.backgrounds[number];
        if (!background.visible) continue;
        SeenCells cells;
        if (is_turned(background))
            cells = {~std::uint64_t{0}, ~std::uint64_t{0}};
        else
            for (const Strip& strip : strips) {
                const int x = strip.scrolls[number].x;
                const int top = strip.scrolls[number].y + strip.from;
                const int bottom = strip.scrolls[number].y + strip.to - 1;
                cells.columns |= SeenCells::some(x >> 3, columns + ((x & 7) != 0 ? 1 : 0), background.width);
                cells.rows |= SeenCells::some(top >> 3, (bottom >> 3) - (top >> 3) + 1, background.height);
            }
        pages_[number].update(canvas_, background, cells);
    }
}

// From behind to the front
void ChipRenderer::list_layers(const Frame& picture) {
    layer_count_ = 0;
    for (int priority = 3; priority >= 0; --priority) {
        for (unsigned number = 4; number-- > 0;)
            if (picture.backgrounds[number].visible && picture.backgrounds[number].priority == priority) layers_[layer_count_++] = {number, priority};
        if (std::ranges::any_of(groups_, [&](const SpriteGroup& group) { return group.priority == priority; })) layers_[layer_count_++] = {sprites_number, priority};
    }
}

// Whether something is mixed only with some of the layers that can be behind it
bool ChipRenderer::needs_marks(const Frame& picture, const LinePart& part) const {
    const Blending& blending = picture.blending;
    unsigned behind = Layers::backdrop;
    for (const Layer& layer : std::span(layers_).first(layer_count_)) {
        const unsigned bit = 1u << layer.number;
        if ((part.rules.layers & bit) == 0) continue;
        const bool mixed = (part.rules.effects && blending.kind == Blending::Kind::mix && (blending.above & bit) != 0) || (layer.number == sprites_number && sprites_.any_see_through());
        const unsigned others = behind & ~(layer.number == sprites_number ? bit : 0u);
        if (mixed && (others & blending.below) != 0 && (others & ~blending.below) != 0) return true;
        behind |= bit;
    }
    return false;
}

void ChipRenderer::draw_part(const Frame& picture, const Strip& strip, const LinePart& part) {
    const Blending& blending = picture.blending;
    const auto effect_on = [&](unsigned bit) { return part.rules.effects && (blending.above & bit) != 0; };
    Look look{.behind = Layers::backdrop, .marks = needs_marks(picture, part)};
    const auto empty = static_cast<Colour>(picture.background_colours[0] & ~seen);
    canvas_.set_area({part.from, strip.from, part.to, strip.to});
    canvas_.fill(fades(blending) && effect_on(Layers::backdrop) ? faded(blending, empty) : empty, (blending.below & Layers::backdrop) != 0);
    if (sprites_apart_ && (part.rules.layers & Layers::sprites) != 0) write_depth(strip);
    for (const Layer& layer : std::span(layers_).first(layer_count_)) {
        const unsigned bit = 1u << layer.number;
        if ((part.rules.layers & bit) == 0) continue;
        look.faded = fades(blending) && effect_on(bit);
        look.mixed = blending.kind == Blending::Kind::mix && effect_on(bit);
        if (layer.number == sprites_number)
            draw_sprites(picture, strip, layer.priority, look);
        else
            draw_background(picture, strip, part, layer.number, look);
        look.behind |= bit;
    }
}

template <class Draw>
void ChipRenderer::paint(const Frame& picture, const Strip& strip, unsigned layer, const Look& look, const Palettes& palettes, Paint paint, Draw draw_with) {
    using Where = Paint::Where;
    using Mark = Paint::Mark;
    const unsigned below = picture.blending.below;
    // Another sprite behind this one is not drawn, see sprites_apart_
    const unsigned behind = look.behind & ~(layer == sprites_number ? Layers::sprites : 0u);
    const bool marks_itself = (below >> layer & 1) != 0;
    const Mark own_mark = !look.marks ? Mark::keep : marks_itself ? Mark::set : Mark::clear;
    paint.palette = palettes.plain.data();
    Paint mixed = paint;
    mixed.mixed = true;
    if (look.faded) paint.palette = palettes.faded.data();
    mixed.part_in_front = strip.above_part;
    mixed.part_behind = strip.below_part;
    if (!look.mixed || (behind & below) == 0 || (behind & ~below) == 0) {
        Paint& one = look.mixed && (behind & below) != 0 ? mixed : paint;
        one.mark = own_mark;
        draw_with(one);
        return;
    }
    // Two times; the first one must not make marks that the second one takes for those of others
    mixed.where = Where::marked;
    paint.where = Where::unmarked;
    mixed.mark = marks_itself ? Mark::keep : Mark::clear;
    paint.mark = marks_itself ? Mark::set : Mark::keep;
    draw_with(marks_itself ? mixed : paint);
    draw_with(marks_itself ? paint : mixed);
}

void ChipRenderer::draw_background(const Frame& picture, const Strip& strip, const LinePart& part, unsigned number, const Look& look) {
    const Background& background = picture.backgrounds[number];
    paint(picture, strip, number, look, backgrounds_, {.texture = pages_[number].texture()}, [&](const Paint& one) {
        canvas_.use(one);
        if (is_turned(background)) {
            const Strip::Scroll& by_line = strips_.by_line()[number - 2];
            const bool straight = background.turn.step_y == 0 && std::abs(background.turn.step_x) == 256 && by_line.x == 0 && std::abs(by_line.y) == 256;
            if (straight)
                draw_straight(background, pages_[number], strip, part, strip.turned[number - 2], by_line.y > 0);
            else
                draw_turned(background, pages_[number], strip, part, strip.turned[number - 2], by_line);
            return;
        }
        const int u = (strip.scrolls[number].x & (background.width * 8 - 1)) + part.from;
        const int v = (strip.scrolls[number].y + strip.from) & (background.height * 8 - 1);
        draw_rectangle(u, v, 1, 1, {part.from, strip.from, part.to, strip.to}, 0);
    });
}

// Every pixel of the texture is one of the screen, perhaps mirrored
void ChipRenderer::draw_straight(const Background& background, const TilePage& page, const Strip& strip, const LinePart& part, Strip::Scroll place, bool downwards) {
    Rect at{part.from, strip.from, part.to, strip.to};
    const int step_u = background.turn.step_x > 0 ? 1 : -1;
    const int step_v = downwards ? 1 : -1;
    int u = (place.x >> 8) + step_u * at.left;
    int v = place.y >> 8;
    int round = 0;
    const int width = background.width * 8;
    const int height = background.height * 8;
    if (background.repeats) {
        u &= width - 1;
        v &= height - 1;
        round = std::max({width, height, 256});  // wider than the screen
    } else {
        // Only what lies inside of the map
        const auto cut_off = [](int& low, int& high, int& texture, int step, int size) {
            const int before = std::max(step > 0 ? -texture : texture - (size - 1), 0);
            low += before;
            texture += step * before;
            high = std::min(high, low + (step > 0 ? size - texture : texture + 1));
            return low < high;
        };
        if (!cut_off(at.left, at.right, u, step_u, width) || !cut_off(at.top, at.bottom, v, step_v, height)) return;
    }
    draw_rectangle(u + page.border_x(), v + page.border_y(), step_u, step_v, at, round);
}

void ChipRenderer::draw_turned(const Background& background, const TilePage& page, const Strip& strip, const LinePart& part, Strip::Scroll place, Strip::Scroll by_line) {
    const Rect area{part.from, strip.from, part.to, strip.to};
    constexpr float one = 1.0F / 256;
    constexpr float little = one / 2;  // so that rounding does not reach the pixel before
    const auto at = [&](int x, int y) {
        const auto pixels = static_cast<float>(x) - 0.5F;
        const auto lines = static_cast<float>(y - strip.from) - 0.5F;
        return TurnedCorner{(static_cast<float>(place.x) + pixels * static_cast<float>(background.turn.step_x) + lines * static_cast<float>(by_line.x)) * one + little + static_cast<float>(page.border_x()),
                            (static_cast<float>(place.y) + pixels * static_cast<float>(background.turn.step_y) + lines * static_cast<float>(by_line.y)) * one + little + static_cast<float>(page.border_y()),
                            static_cast<float>(x), static_cast<float>(y), 0};
    };
    std::array<TurnedCorner, 8> corners{at(area.left, area.top), at(area.right, area.top), at(area.right, area.bottom), at(area.left, area.bottom)};
    canvas_.draw_turned(std::span(corners).first(4));
}

// From this pixel of the texture on, forwards or backwards. Backwards it begins one round of the texture later: no place may be below zero.
// In pieces, because the chip reads narrow ones faster
void ChipRenderer::draw_rectangle(int u, int v, int step_u, int step_v, const Rect& at, int round) {
    constexpr int piece = 64;
    const int back = round + 1;
    const std::size_t first = corners_used_;
    const int v_start = v + (step_v > 0 ? 0 : back);
    for (int x = at.left; x < at.right && corners_used_ + 2 <= corners_.size(); x += piece) {
        const int end = std::min(x + piece, at.right);
        const int u_start = u + step_u * (x - at.left) + (step_u > 0 ? 0 : back);
        const auto corner = [&](int at_u, int at_v, int at_x, int at_y) {
            corners_[corners_used_++] = {static_cast<std::uint16_t>(at_u), static_cast<std::uint16_t>(at_v), static_cast<std::int16_t>(at_x), static_cast<std::int16_t>(at_y), 0};
        };
        corner(u_start, v_start, x, at.top);
        corner(u_start + step_u * (end - x), v_start + step_v * (at.bottom - at.top), end, at.bottom);
    }
    canvas_.draw(std::span<const Corner>(corners_).subspan(first, corners_used_ - first));
}

void ChipRenderer::draw_group(const SpriteGroup& group) {
    if (group.turned_corners != 0)
        canvas_.draw_turned(std::span(group.turned).first(static_cast<std::size_t>(group.turned_corners)));
    else
        canvas_.draw(group.corners);
}

// Which sprite is in front does not depend on the backgrounds
void ChipRenderer::write_depth(const Strip& strip) {
    for (const SpriteGroup& group : groups_) {
        if (group.bottom <= strip.from || group.top >= strip.to) continue;
        canvas_.use({.texture = group.texture, .palette = sprites_colours_.plain.data(), .part_of_palette = group.palette, .depth = Paint::Depth::only_write});
        draw_group(group);
    }
}

void ChipRenderer::draw_sprites(const Frame& picture, const Strip& strip, int priority, const Look& look) {
    for (const SpriteGroup& group : groups_) {
        if (group.priority != priority || group.bottom <= strip.from || group.top >= strip.to) continue;
        Look own = look;
        own.mixed = look.mixed || group.see_through;
        const Paint how{.texture = group.texture, .part_of_palette = group.palette, .depth = sprites_apart_ ? Paint::Depth::equal : Paint::Depth::ignore};
        paint(picture, strip, sprites_number, own, sprites_colours_, how, [&](const Paint& one) {
            canvas_.use(one);
            draw_group(group);
        });
    }
}

}  // namespace renderers::chip
