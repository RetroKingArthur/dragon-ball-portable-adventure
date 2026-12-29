#include "Backends/Renderer/Software/QuickRenderer.hpp"

#include "Engine/Renderer/Colours/Colours.hpp"

#include <algorithm>
#include <memory>
#include <new>

namespace renderers {
namespace {

using namespace quick;

bool is_rare(const Frame& picture) {
    if (picture.sprite_window) return true;
    if (picture.background_mosaic_x > 1 || picture.background_mosaic_y > 1)
        for (const Background& background : picture.backgrounds)
            if (background.visible && background.mosaic) return true;
    if (picture.sprites_visible && (picture.sprite_mosaic_x > 1 || picture.sprite_mosaic_y > 1))
        for (const Sprite& sprite : picture.sprites)
            if (sprite.mosaic) return true;
    return false;
}

void colour_front(const Blending& blending, bool effects, const Colour* colours, Range range, const LayerLine<Front>& line, std::span<Colour, screen_width> out) {
    const auto strength = static_cast<std::uint32_t>(blending.strength);
    const auto change = [&](auto changed) {
        for (auto x = static_cast<std::size_t>(range.from); x < static_cast<std::size_t>(range.to); ++x) {
            const unsigned code = line[x];
            const Colour colour = colours[colour_of(code)];
            out[x] = (blending.above & layer_bit(code)) != 0 ? changed(colour) : colour;
        }
    };
    if (effects && blending.kind == Blending::Kind::brighter)
        change([&](Colour colour) { return brighter(colour, strength); });
    else if (effects && blending.kind == Blending::Kind::darker)
        change([&](Colour colour) { return darker(colour, strength); });
    else
        for (auto x = static_cast<std::size_t>(range.from); x < static_cast<std::size_t>(range.to); ++x) out[x] = colours[colour_of(line[x])];
}

void colour_both(const Blending& blending, bool effects, const Colour* colours, Range range, const LayerLine<FrontAndBehind>& line, std::span<Colour, screen_width> out) {
    const auto above_part = static_cast<std::uint32_t>(blending.above_part);
    const auto below_part = static_cast<std::uint32_t>(blending.below_part);
    const auto strength = static_cast<std::uint32_t>(blending.strength);
    const unsigned above = effects ? blending.above : 0;
    for (auto x = static_cast<std::size_t>(range.from); x < static_cast<std::size_t>(range.to); ++x) {
        const unsigned front = line[x] & 0xffff;
        const unsigned behind = line[x] >> 16;
        const Colour colour = colours[colour_of(front)];
        const bool is_above = (above & layer_bit(front)) != 0;
        const bool shows = (blending.below & layer_bit(behind)) != 0;
        if (shows && ((front & see_through) != 0 || (is_above && blending.kind == Blending::Kind::mix)))
            out[x] = mix(colour, colours[colour_of(behind)], above_part, below_part);
        else if (is_above && blending.kind == Blending::Kind::brighter)
            out[x] = brighter(colour, strength);
        else if (is_above && blending.kind == Blending::Kind::darker)
            out[x] = darker(colour, strength);
        else
            out[x] = colour;
    }
}

}  // namespace

template <class Pixel>
void QuickLines::paint_layers(const Frame& picture, int y, const LinePart& part, LayerLine<Pixel>& line) const {
    const Range range{part.from, part.to};
    constexpr unsigned backdrop = code_of(backdrop_layer, 0);
    std::fill(line.begin() + range.from, line.begin() + range.to, static_cast<Pixel>(sizeof(Pixel) == sizeof(Front) ? backdrop : backdrop << 16 | backdrop));
    for (int priority = 3; priority >= 0; --priority) {
        for (unsigned number = 4; number-- > 0;) {
            const Background& background = picture.backgrounds[number];
            if (background.visible && background.priority == priority && (part.rules.layers >> number & 1) != 0) paint_background(background, number, y, range, line);
        }
        if ((part.rules.layers & Layers::sprites) != 0) sprites_.paint(priority, range, line);
    }
}

void QuickLines::draw_line(const Frame& picture, int y, std::span<Colour, screen_width> out) {
    if (picture.blank || is_rare(picture)) {
        draw_exact_line(picture, y, out);
        return;
    }
    sprites_.make(picture, y);
    const Blending& blending = picture.blending;
    for (const LinePart& part : cut_by_windows(picture, y, parts_)) {
        const Range range{part.from, part.to};
        const bool mixes = blending.below != 0 && ((part.rules.effects && blending.kind == Blending::Kind::mix && blending.above != 0) || sprites_.any_see_through());
        if (mixes) {
            paint_layers(picture, y, part, both_);
            colour_both(blending, part.rules.effects, colours_.data(), range, both_, out);
        } else {
            paint_layers(picture, y, part, front_);
            colour_front(blending, part.rules.effects, colours_.data(), range, front_, out);
        }
    }
}

void QuickLines::draw(FrameSource& source, Pixels& out) {
    for (int y = 0; y < screen_height; ++y) {
        const Frame& picture = source.line(y);
        if (y == 0) {
            sprites_.begin(picture);
            std::ranges::copy(picture.background_colours, colours_.begin());
            std::ranges::copy(picture.sprite_colours, colours_.begin() + sprite_colours);
        }
        draw_line(picture, y, std::span(out).subspan(static_cast<std::size_t>(y * screen_width)).first<screen_width>());
    }
}

QuickRenderer::QuickRenderer(std::span<std::byte> quick_memory)
    : place_(quick_memory.size() < sizeof(QuickLines) ? nullptr : quick_memory.data()), lines_(place_ != nullptr ? new (place_) QuickLines : new QuickLines) {}

QuickRenderer::~QuickRenderer() {
    if (place_ != nullptr)
        std::destroy_at(lines_);
    else
        delete lines_;
}

const Pixels* QuickRenderer::draw(FrameSource& source) {
    Pixels& out = pages_.next();
    lines_->draw(source, out);
    return &out;
}

}  // namespace renderers
