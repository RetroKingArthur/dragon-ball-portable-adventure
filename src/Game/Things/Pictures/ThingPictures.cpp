#include "Game/Things/Pictures/ThingPictures.hpp"

#include <algorithm>
#include <span>

namespace game {
namespace {

constexpr int palette_count = 16;
constexpr std::uint32_t picture_memory = 0x06000000;
constexpr std::uint32_t always_there = 0x06011800;
constexpr int colours_always_there = 4;

// Hits and their like are in front of everything
bool is_in_front(int animation) { return animation == 69 || (animation >= 71 && animation <= 74); }

}  // namespace

void ThingPictures::begin(int palettes_in_use) {
    first_ = palettes_in_use;
    palettes_.assign(static_cast<std::size_t>(palette_count - first_), {});
    tiles_.clear();
}

void ThingPictures::end() {
    for (const Tiles& one : tiles_)
        if (one.place != ThingSprite::nowhere) room_.give_back(one.place - picture_memory);
    tiles_.clear();
}

bool ThingPictures::give(ThingState& thing, int tiles, engine::AnimationName animation, Colours colours) {
    ThingSprite::Flags how{.priority = 2};
    int order = 10;
    int palette = 0;
    std::uint32_t place = ThingSprite::nowhere;
    const bool is_helper = thing.kind == ThingState::Kind::helper;
    if (is_helper) {
        const bool in_front = is_in_front(animation.number);
        how.priority = in_front ? 1 : 2;
        order = in_front ? 6 : 7;
    } else if (thing.kind == ThingState::Kind::placed) {
        order = 16;
    }
    if (is_helper && tiles >= tiles_always_there) {
        thing.flags.shares_tiles = how.keeps_tiles = how.keeps_colours = true;
        place = always_there;
        palette = colours_always_there;
    } else if (is_helper || thing.kind == ThingState::Kind::placed) {
        how.keeps_colours = true;
        palette = thing.sprite.palette;
        if (palette == 0) {
            thing.flags.has_palette = true;
            palette = palette_for(animation, colours);
        }
    }
    if (tiles == 0)
        place = ThingSprite::first_tile;
    else if (place == ThingSprite::nowhere)
        place = thing.flags.shares_tiles ? shared_tiles(tiles, animation) : room_.take(tiles) + picture_memory;
    thing.sprite.set_up(place, order, animation, palette, how);
    return place != ThingSprite::nowhere;
}

void ThingPictures::take_back(const ThingState& thing) {
    if (thing.sprite.tiles != ThingSprite::nowhere && !thing.flags.shares_tiles) room_.give_back(thing.sprite.tiles - picture_memory);
    if (thing.sprite.palette != 0 && thing.flags.has_palette) give_colours_back(thing.sprite.palette);
}

std::uint32_t ThingPictures::shared_tiles(int count, engine::AnimationName animation) {
    if (const auto found = std::ranges::find(tiles_, animation.number, &Tiles::animation); found != tiles_.end()) return found->place;
    const std::uint32_t place = room_.take(count) + picture_memory;
    tiles_.push_back({place, animation.number});
    engine::Sprite loader{.animation = animation, .running = {0, ThingSprite::nothing_yet}, .place = place - picture_memory, .keeps_colours = true};
    animator_.step(loader);
    return place;
}

int ThingPictures::find(int animation, Colours colours) {
    if (colours == Colours::own) return palette_count;
    const auto found = std::ranges::find_if(palettes_, [&](const Palette& one) { return one.animation == animation && one.colours == colours; });
    if (found == palettes_.end()) return palette_count;
    ++found->users;
    return first_ + static_cast<int>(found - palettes_.begin());
}

int ThingPictures::palette_for(engine::AnimationName animation, Colours colours) {
    if (const int found = find(animation.number, colours); found < palette_count) return found;
    const auto free = std::ranges::find(palettes_, 0, &Palette::users);
    if (free == palettes_.end()) return palette_count - 1;  // it has to take what is there
    *free = {.users = 1, .animation = animation.number, .colours = colours};
    const int palette = first_ + static_cast<int>(free - palettes_.begin());
    load_colours(animation, palette);
    return palette;
}

void ThingPictures::load_colours(engine::AnimationName animation, int palette) {
    engine::Sprite loader{.animation = animation, .running = {0, ThingSprite::nothing_yet}, .palette = palette, .keeps_tiles = true};
    animator_.step(loader);
}

void ThingPictures::load_what_is_always_there() {
    engine::Sprite tiles{.animation = {69, 0}, .running = {0, ThingSprite::nothing_yet}, .place = always_there - picture_memory, .keeps_colours = true};
    animator_.step(tiles);

    constexpr int reds = 3;
    constexpr std::array<engine::Colour, 15> of_reds{0x000d, 0x573f, 0x001d, 0x001c, 0x001b, 0x001a, 0x0019, 0x0018, 0x0017, 0x0016, 0x0015, 0x425f, 0x31df, 0x29bf, 0x0008};
    colours_.load_sprites(of_reds, reds * 16 + 1);
    for (std::uint8_t i = 0; i < 3; ++i) load_colours({77, i}, colours_always_there + i);
}

void ThingPictures::load_first_colours(engine::AnimationName animation, int palette, int count) {
    std::array<engine::Colour, 16> before{};
    for (int i = count; i < 16; ++i) before[static_cast<std::size_t>(i)] = colours_.sprite_colour(palette * 16 + i);
    load_colours(animation, palette);
    colours_.load_sprites(std::span{before}.subspan(static_cast<std::size_t>(count)), palette * 16 + count);
}

void ThingPictures::tint_colours(int palette, const Tint& tint) {
    constexpr int highest = 31;
    const auto part = [&](engine::Colour colour, int shift, int more) { return std::clamp((colour >> shift & highest) + (more * tint.strength >> 8), 0, highest) << shift; };
    std::array<engine::Colour, 16> colours{};
    int from = palette * 16;
    for (engine::Colour& colour : colours) colour = colours_.sprite_colour(from++);
    for (engine::Colour& colour : std::span{colours}.subspan(1))
        colour = static_cast<engine::Colour>(part(colour, 0, tint.red) | part(colour, 5, tint.green) | part(colour, 10, tint.blue));
    colours_.load_sprites(colours, palette * 16);
}

void ThingPictures::keep_colours(int palette, int number) {
    int from = palette * 16;
    for (engine::Colour& colour : kept_.at(static_cast<std::size_t>(number))) colour = colours_.sprite_colour(from++);
}

void ThingPictures::load_kept_colours(int number, int palette) { colours_.load_sprites(kept_.at(static_cast<std::size_t>(number)), palette * 16); }

void ThingPictures::give_colours_back(int palette) {
    if (palette < first_ || palette >= palette_count) return;
    Palette& one = palettes_[static_cast<std::size_t>(palette - first_)];
    if (one.colours != Colours::kept) one.users = std::max(one.users - 1, 0);
}

}  // namespace game
