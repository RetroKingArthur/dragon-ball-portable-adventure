#include "Engine/Renderer/Fades/ColourFades.hpp"

#include <algorithm>
#include <utility>

namespace engine {
namespace {

constexpr int colours_in_palette = 16;
constexpr int brightest = 31;

Colour changed(Colour colour, int red, int green, int blue) {
    const auto part = [colour](int shift, int by) { return std::clamp((colour >> shift & brightest) + by, 0, brightest) << shift; };
    return static_cast<Colour>(part(0, red) | part(5, green) | part(10, blue));
}

}  // namespace

void ColourFade::change(std::span<Colour, 256> palettes, std::uint16_t which, bool with_backdrop) const {
    const int red = kind == Kind::brighter || kind == Kind::redder ? level : -level;
    const int others = kind == Kind::brighter ? level : -level;
    for (int i = 0; i < static_cast<int>(palettes.size()); ++i) {
        const bool shows = i % colours_in_palette != 0 || (i == 0 && with_backdrop);
        Colour& colour = palettes[static_cast<std::size_t>(i)];
        if ((which >> i / colours_in_palette & 1) != 0 && shows) colour = changed(colour, red, others, others);
    }
}

void ColourFade::move() {
    const auto end = [this] { flags = static_cast<std::uint8_t>((flags | over) & ~(copies | arrived | in_pause)); };
    if (kind == Kind::darker_letters) {
        if (level == target) {
            if (!has(stays)) end();
            return;
        }
        position = static_cast<std::int16_t>(position + speed);
        level = static_cast<std::int8_t>(position >> 8);
        return;
    }
    position = static_cast<std::int16_t>(position + speed);
    level = static_cast<std::int8_t>(position >> 8);
    if (!((level <= target && speed < 0) || (level >= target && speed > 0))) return;
    // The goal itself is shown for one step at least
    if (!has(arrived)) {
        level = target;
        flags |= arrived;
    } else if (has(stays)) {
        position = static_cast<std::int16_t>(target << 8);
        level = target;
    } else {
        end();
    }
}

ColourFade& ColourFades::begin(int number, Way way) {
    if (const auto place = std::ranges::find(order_, number); place != order_.end()) remove(static_cast<std::size_t>(place - order_.begin()));
    constexpr std::int8_t white = 31;
    constexpr std::int16_t speed = 0x200;
    const bool to_white = way == Way::to_white;
    ColourFade& fade = fades_[static_cast<std::size_t>(number)];
    fade.kind = ColourFade::Kind::brighter;
    fade.level = to_white ? 0 : white;
    fade.target = to_white ? white : 0;
    fade.priority = 10;
    fade.flags = static_cast<std::uint8_t>(ColourFade::copies | (to_white ? ColourFade::stays : 0));
    fade.sprite_palettes = fade.background_palettes = 0xffff;
    fade.speed = to_white ? speed : -speed;
    fade.position = static_cast<std::int16_t>(fade.level << 8);
    if (!std::exchange(running_, true)) {
        start_();
        order_.fill(none);
    }
    insert(number, 0);
    return fade;
}

// Behind those that are less important or as important as this one
void ColourFades::insert(int fade, std::size_t at) {
    const auto priority = [this](int number) { return fades_[static_cast<std::size_t>(number)].priority; };
    for (; at < count; ++at) {
        if (order_[at] == none) {
            order_[at] = fade;
            return;
        }
        if (priority(order_[at]) > priority(fade)) std::swap(order_[at], fade);
    }
}

void ColourFades::remove(std::size_t at) {
    std::ranges::rotate(order_.begin() + static_cast<std::ptrdiff_t>(at), order_.begin() + static_cast<std::ptrdiff_t>(at) + 1, order_.end());
    order_.back() = none;
}

// Only the half that a fade needs: the other one is shown as it was copied last
bool ColourFades::copy(std::span<const Colour, 512> colours) {
    bool background = false;
    bool sprites = false;
    for (const ColourFade& fade : fades_) {
        if (fade.has(ColourFade::only_moves) || !fade.has(ColourFade::copies)) continue;
        background = background || fade.background_palettes != 0;
        sprites = sprites || fade.sprite_palettes != 0;
    }
    if (background) std::ranges::copy(colours.first<256>(), shown_.begin());
    if (sprites) std::ranges::copy(colours.last<256>(), shown_.begin() + 256);
    return background || sprites;
}

ColourFades::Result ColourFades::step(std::span<const Colour, 512> colours, bool paused) {
    Result result{.copied = copy(colours)};
    if (paused && std::ranges::none_of(fades_, [](const ColourFade& fade) { return fade.has(ColourFade::in_pause); })) return {};
    for (std::size_t i = 0; i < count && order_[i] != none;) {
        ColourFade& fade = fades_[static_cast<std::size_t>(order_[i])];
        if (!fade.has(ColourFade::only_moves)) {
            fade.change(std::span(shown_).first<256>(), fade.background_palettes, fade.kind != ColourFade::Kind::darker_letters);
            fade.change(std::span(shown_).last<256>(), fade.sprite_palettes, false);
            result.changed = true;
        }
        if (!fade.has(ColourFade::over) && (!paused || fade.has(ColourFade::in_pause))) fade.move();
        if (fade.has(ColourFade::over))
            remove(i);
        else
            ++i;
    }
    result.over = order_[0] == none;
    return result;
}

}  // namespace engine
