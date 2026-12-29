#include "Game/Fight/Display/FightEffects.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr std::uint32_t loaded_before = engine::SpriteList::sprite_tiles + 0x2800;  // tiles that are always there
constexpr std::uint32_t first_room = engine::SpriteList::sprite_tiles + 0x3800;     // for those that load their own
constexpr int room = 0x2c00;
constexpr int digit_room = 0x120;
constexpr int normal_speed = 16;
constexpr int number_steps = 90;
constexpr int word = 75;  // among the effects: what stands beside the number of hits
constexpr engine::AnimationName digits{33, 10};

engine::Sprite sprite_of(engine::AnimationName animation, std::uint32_t place, int palette) {
    engine::Sprite sprite;
    sprite.animation = animation;
    sprite.running = {animation.number, 255};
    sprite.order = 4;
    sprite.priority = 1;
    sprite.place = place;
    sprite.palette = palette;
    return sprite;
}

void restart(engine::Sprite& sprite) {
    sprite.time = 0;
    sprite.running = {0xffff, 255};
}

}  // namespace

FightEffects::FightEffects(const ScreenTools& tools, const FightData& data, const FightSight& sight, const FightCamera& camera)
    : tools_(tools), data_(data), sight_(sight), camera_(camera) {}

void FightEffects::begin() {
    for (Effect& effect : effects_) effect.sprite = sprite_of({76, 0}, loaded_before, 2);
    constexpr int palette = 14;
    constexpr int digit_y = 28;
    constexpr std::uint32_t word_place = engine::SpriteList::sprite_tiles + 0x7e00;
    int left = 0;
    for (HitNumber& number : numbers_) {
        const auto put = [&](engine::Sprite& sprite, engine::AnimationName look, std::uint32_t place, int x, int y) {
            sprite = sprite_of(look, place, palette);
            sprite.x = static_cast<std::int16_t>(left + x);
            sprite.y = static_cast<std::int16_t>(y);
        };
        put(number.word, data_.effect(word).animation, word_place, 48, 32);
        put(number.ones, digits, loaded_before, 26, digit_y);
        put(number.tens, digits, loaded_before, 9, digit_y);
        number.ones.keeps_colours = number.tens.keeps_colours = true;
        left += 151;
    }
}

bool FightEffects::step(const Input&) {
    used_room_ = 0;
    step_number(0);
    step_number(1);
    for (Effect& effect : effects_) {
        if (effect.kind == 0) continue;
        if (!step_effect(effect)) continue;  // no room for its tiles: it waits
        // One that has come to its end begins anew when it is asked for again: its kind is 0 by now
        if (&effect >= effects_.data() + once_only) effect.last_kind = std::exchange(effect.kind, 0);
    }
    return true;
}

void FightEffects::start(Effect& effect, int kind) const {
    effect.sprite.animation = data_.effect(kind).animation;
    effect.age = 0;
    effect.speed = 256;
    restart(effect.sprite);
}

void FightEffects::add(int kind, Look look, FightCamera::Place place) {
    const auto free = std::ranges::find(effects_.begin(), effects_.begin() + once_only, 0, &Effect::kind);
    if (free == effects_.begin() + once_only) return;
    start(*free, kind);
    free->kind = kind;
    free->place = place;
    if (data_.effect(kind).fast) free->speed *= 2;
    free->sprite.kind = look.see_through ? engine::Sprite::Kind::see_through : engine::Sprite::Kind::normal;
    free->sprite.mirrored = look.mirrored;
    free->sprite.upside_down = look.upside_down;
}

void FightEffects::show_for(Owner owner, int kind, Look look, FightCamera::Place place) {
    Effect& effect = of(owner);
    effect.place = place;
    effect.kind = kind;
    effect.sprite.kind = look.see_through ? engine::Sprite::Kind::see_through : engine::Sprite::Kind::normal;
    effect.sprite.mirrored = look.mirrored;
    effect.sprite.upside_down = look.upside_down;
    if (effect.last_kind == kind) return;
    constexpr int first_palette = 3;
    start(effect, kind);
    effect.sprite.palette = first_palette + static_cast<int>(owner);
}

void FightEffects::forget_hits() {
    for (HitNumber& number : numbers_) number.shown = 1;
}

std::uint32_t FightEffects::take_room(int size) {
    const std::uint32_t place = first_room + static_cast<std::uint32_t>(used_room_);
    used_room_ += size;
    return place;
}

void FightEffects::step_number(int side) {
    HitNumber& number = numbers_[static_cast<std::size_t>(side)];
    const int hits = sight_.hits(side);
    if (hits > 1 && hits > number.shown) {
        number.left = number_steps;
        number.shown = hits;
        show_new_number(number, hits);
        return;
    }
    if (number.left != 0) {
        show_old_number(number);
        --number.left;
    }
    number.shown = hits;
}

void FightEffects::show_new_number(HitNumber& number, int hits) {
    if (!words_ready_)
        for (HitNumber& one : numbers_) {
            tools_.animator.step(one.word);
            one.word.keeps_tiles = one.word.keeps_colours = true;
        }
    words_ready_ = true;
    hits = std::min(hits, 99);
    const auto show = [&](engine::Sprite& digit, int value) {
        digit.animation.variant = static_cast<std::uint8_t>(value);
        digit.running.variant = 255;
        digit.speed = normal_speed;
        digit.place = take_room(digit_room);
        tools_.animator.step(digit);
        tools_.sprites.show(digit);
    };
    number.has_tens = hits > 9;
    number.tens.speed = normal_speed;
    if (number.has_tens) show(number.tens, hits / 10);
    show(number.ones, hits % 10);
    tools_.sprites.show(number.word);
}

void FightEffects::show_old_number(HitNumber& number) {
    // They shake, and then they stay as they are
    static constexpr std::array<int, 9> jumps{4, 3, 0, 3, 2, 0, 1, 0, 0};
    constexpr int no_jumps = number_steps - static_cast<int>(jumps.size());
    constexpr int last_picture = 4;
    const int age = number_steps - number.left;
    const auto show = [&](engine::Sprite& digit) {
        const std::int16_t y = digit.y;
        if (age >= last_picture) digit.speed = 0;
        tools_.animator.start_at(digit, std::min(age, last_picture));
        if (number.left > no_jumps) digit.y = static_cast<std::int16_t>(y + jumps[static_cast<std::size_t>(number.left - no_jumps - 1)]);
        tools_.sprites.show(digit);
        digit.y = y;
    };
    if (number.has_tens) number.tens.place = take_room(digit_room);
    number.ones.place = take_room(digit_room);
    if (number.has_tens) show(number.tens);
    show(number.ones);
    tools_.sprites.show(number.word);
}

bool FightEffects::step_effect(Effect& effect) {
    const FightData::Effect& about = data_.effect(effect.kind);
    FightCamera::Place place = effect.place;
    if (!about.on_screen) {
        place.x -= camera_.place().x;
        place.y -= camera_.place().y;
    }
    effect.sprite.x = static_cast<std::int16_t>(place.x);
    effect.sprite.y = static_cast<std::int16_t>(place.y);
    if (about.room != 0) {
        if (used_room_ + about.room > room) return false;
        effect.sprite.place = take_room(about.room);
    }
    if (!tools_.animator.start_at(effect.sprite, effect.age >> 8)) {
        effect.last_kind = std::exchange(effect.kind, 0);
        effect.sprite.place = loaded_before;
    }
    // After 256 steps the age begins anew, and with it an effect that still lasts, as in the original
    effect.age = (effect.age + (effect.speed >> sight_.slowness())) % (256 * 256);
    if (effect.kind != 0) tools_.sprites.show(effect.sprite, about.room == 0);
    return true;
}

FighterFlash::FighterFlash(const ScreenTools& tools, const FightData& data, const FightSight& sight, int side)
    : tools_(tools), data_(data), sight_(sight), side_(side) {
    for (int i = 0; i < 16; ++i) own_[static_cast<std::size_t>(i)] = tools_.palettes.sprite_colour(side_ * 16 + i);
}

FighterFlash::~FighterFlash() { load(own_); }

// It is seen as soon as other colours of sprites change too
void FighterFlash::load(std::span<const engine::Colour> colours) const { tools_.palettes.load_sprites(colours, side_ * 16, engine::Palettes::When::with_others); }

bool FighterFlash::step(const Input&) {
    if ((left_ & 2) != 0)
        load(own_);
    else
        load(data_.fighter(sight_.fighter(side_).character).flash_colours);
    tools_.palettes.load_background({}, 0);  // the original brings those of the backgrounds to the screen instead
    return --left_ >= 0;
}

bool SignFlash::step(const Input&) {
    constexpr int palette = 5;
    constexpr int steps = 4;
    std::array<engine::Colour, 16> white{};
    white.fill(0x7fff);
    tools_.palettes.load_sprites(white, palette * 16);
    effects_.begin_anew(FightEffects::Owner::sign);
    return ++steps_ < steps;
}

}  // namespace game
