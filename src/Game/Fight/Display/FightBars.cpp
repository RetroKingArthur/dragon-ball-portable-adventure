#include "Game/Fight/Display/FightBars.hpp"

#include "Game/Screens/Stage.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr std::uint16_t bar_pictures = 62;
constexpr std::uint16_t name_pictures = 63;
constexpr std::uint16_t face_pictures = 68;
constexpr int behind = 9;
constexpr int digits_order = 8;
constexpr int in_front = 2;
constexpr int cells_in_front = 1;
constexpr int clock_palette = 13;
constexpr int first_energy_palette = 7;
constexpr int first_health_palette = 9;
constexpr int guard_palette = 10;
constexpr int first_badge_palette = 14;
constexpr int energy_y = 144;
constexpr int cells_of_health = 8;
constexpr int cells_of_guard = 4;

constexpr std::uint32_t tiles_at(std::uint32_t offset) { return engine::SpriteList::sprite_tiles + offset; }

struct Look {
    engine::AnimationName animation;
    std::uint32_t place;
    int order;
    int priority;
    int palette;
    int x = 0;
    int y = 0;
};

engine::Sprite sprite_of(const Look& look) {
    engine::Sprite sprite;
    sprite.animation = look.animation;
    sprite.running = {look.animation.number, 255};
    sprite.place = look.place;
    sprite.order = look.order;
    sprite.priority = look.priority;
    sprite.palette = look.palette;
    sprite.x = static_cast<std::int16_t>(look.x);
    sprite.y = static_cast<std::int16_t>(look.y);
    return sprite;
}

engine::AnimationName bar_picture(int variant) { return {bar_pictures, static_cast<std::uint8_t>(variant)}; }

}  // namespace

FightBars::FightBars(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightEffects& effects, Setup setup)
    : tools_(tools), data_(data), sight_(sight), effects_(effects), setup_(setup), seconds_(setup.seconds) {}

void FightBars::begin() {
    set_up_pieces();
    set_up_cells();
    for (const Piece piece : {badge, energy_start, energy_end, frame, other_frame, clock, face, other_face, name, other_name}) prepare(pieces_[piece]);
}

void FightBars::set_up_pieces() {
    const FighterSight first = sight_.fighter(0);
    const FighterSight second = sight_.fighter(1);
    constexpr int unknown_name = 11;
    constexpr int cell_width = 16;
    const auto face_of = [](const FighterSight& fighter) {
        constexpr int piccolo = 6;
        constexpr int old_piccolo = 11;
        constexpr int old_look = 2;
        return static_cast<std::uint8_t>(fighter.character == piccolo && fighter.look == old_look ? old_piccolo : fighter.character);
    };
    const auto name_of = [&](int character) { return engine::AnimationName{name_pictures, static_cast<std::uint8_t>(character)}; };
    pieces_[frame] = sprite_of({bar_picture(0), tiles_at(0x6800), behind, 3, clock_palette, 0, 3});
    pieces_[other_frame] = sprite_of({bar_picture(0), tiles_at(0x6800), behind, 3, clock_palette, 240, 3});
    pieces_[clock] = sprite_of({bar_picture(10), tiles_at(0x6ce0), behind, 3, clock_palette, 104, -4});
    pieces_[face] = sprite_of({{face_pictures, face_of(first)}, tiles_at(0x7000), behind, 3, 0, -1, 0});
    pieces_[other_face] = sprite_of({{face_pictures, face_of(second)}, tiles_at(0x7300), behind, 3, 1, 241, 0});
    pieces_[face].keeps_colours = pieces_[other_face].keeps_colours = true;
    pieces_[name] = sprite_of({name_of(first.character), tiles_at(0x7600), behind, 3, clock_palette, 32, 3});
    pieces_[other_name] = sprite_of({name_of(setup_.second_is_unknown ? unknown_name : second.character), tiles_at(0x7800), behind, 3, clock_palette,
                                     setup_.second_is_unknown ? 182 : 208 - data_.name_widths.at(static_cast<std::size_t>(second.character)), 3});
    pieces_[badge] = sprite_of({bar_picture(69), tiles_at(0x7a00), in_front, 1, first_badge_palette, 0, 136});
    pieces_[energy_start] = sprite_of({bar_picture(42), tiles_at(0x7de0), in_front, 1, first_energy_palette, 16, energy_y});
    pieces_[energy_end] = sprite_of({bar_picture(43), tiles_at(0x7dc0), in_front, 1, first_energy_palette, first.energy_cells * cell_width + 24, energy_y});
    pieces_[other_badge] = sprite_of({bar_picture(69), tiles_at(0x7a00), in_front, 1, first_badge_palette + 1, 216, 136});
    pieces_[other_energy_end] = sprite_of({bar_picture(43), tiles_at(0x7dc0), in_front, 1, first_energy_palette + 1, 216, energy_y});
    pieces_[other_energy_start] = sprite_of({bar_picture(42), tiles_at(0x7de0), in_front, 1, first_energy_palette + 1, 208 - second.energy_cells * cell_width, energy_y});
    pieces_[other_frame].mirrored = pieces_[other_face].mirrored = true;
}

void FightBars::set_up_cells() {
    const auto place = [](std::uint32_t first, std::size_t number, std::uint32_t size) { return tiles_at(first + static_cast<std::uint32_t>(number) * size); };
    for (std::size_t i = 0; i < charge_cells_.size(); ++i)
        charge_cells_[i] = sprite_of({bar_picture(44 + static_cast<int>(i)), place(0x2000, i, 64), cells_in_front, 1, first_energy_palette});
    for (std::size_t i = 0; i < energy_cells_.size(); ++i)
        energy_cells_[i] = sprite_of({bar_picture(60 + static_cast<int>(i)), place(0x2400, i, 64), cells_in_front, 1, first_energy_palette});
    for (std::size_t i = 0; i < health_cells_.size(); ++i) {
        health_cells_[i] = sprite_of({bar_picture(9 - static_cast<int>(i)), place(0x6400, i, 32), digits_order, 3, first_health_palette});
        guard_cells_[i] = sprite_of({bar_picture(41 - static_cast<int>(i)), place(0x65a0, i, 32), digits_order, 3, guard_palette});
        prepare(health_cells_[i]);
        prepare(guard_cells_[i]);
    }
}

void FightBars::prepare(engine::Sprite& sprite) const {
    if (!tools_.animator.step(sprite)) tools_.animator.step(sprite);
    sprite.keeps_tiles = sprite.keeps_colours = true;
}

bool FightBars::step(const Input&) {
    if (state_ == State::slides) {
        if (!std::ranges::all_of(slides_, &Slide::done)) return true;
        for (std::unique_ptr<Companion>& companion : slide_companions_) companion.reset();  // from the first to the last
        slide_companions_.clear();
        busy_ = false;
        state_ = State::shown;
        tools_.stage.start(std::make_unique<StandingBars>(tools_, sight_, *this));
        return true;
    }
    if (state_ == State::counts) count_down();
    if (state_ != State::idle) show_all();
    return true;
}

void FightBars::slide_in() {
    for (const Piece piece : {other_badge, other_energy_end, other_energy_start}) prepare(pieces_[piece]);
    for (engine::Sprite& cell : energy_cells_) prepare(cell);
    for (engine::Sprite& cell : charge_cells_) prepare(cell);
    const auto come = [&](int number, Slide slide) {
        slides_[static_cast<std::size_t>(number)] = slide;
        if (number >= pieces) return;
        engine::Sprite& sprite = pieces_[static_cast<std::size_t>(number)];
        sprite.x = static_cast<std::int16_t>(sprite.x - slide.x);
        sprite.y = static_cast<std::int16_t>(sprite.y - slide.y);
    };
    for (const Piece piece : {frame, other_frame, clock}) come(piece, {.y = 64, .step_y = 2});
    come(face, {.x = 64, .step_x = 2});
    come(other_face, {.x = -64, .step_x = -2});
    come(name, {.x = 128, .step_x = 4});
    come(other_name, {.x = -128, .step_x = -4});
    for (const Piece piece : {energy_start, energy_end, other_energy_end, other_energy_start}) come(piece, {.y = -128, .step_y = -2});
    for (const Piece piece : {badge, other_badge}) come(piece, {.y = -256, .step_y = -4});
    come(energy_slide, {.y = -128, .step_y = -2});
    come(health_slide, {.y = 64, .step_y = 2});
    for (int i = 0; i < slides; ++i) slide_companions_.push_back(tools_.stage.open(std::make_unique<BarSlide>(*this, i)));
    busy_ = true;
    state_ = State::slides;
}

void FightBars::step_slide(int number) {
    Slide& slide = slides_[static_cast<std::size_t>(number)];
    if (number < pieces) {
        slide_piece(number);
        return;
    }
    if (number == health_slide && slide.y == 0) {
        fill_health();
        return;
    }
    if (slide.y != 0) slide.y -= slide.step_y;
    if (number == health_slide) {
        show_health(-slide.y);
        return;
    }
    slide.done = slide.y == 0;
    show_energy_of(0, energy_y - slide.y);
    show_energy_of(1, energy_y - slide.y);
}

void FightBars::slide_piece(int number) {
    Slide& slide = slides_[static_cast<std::size_t>(number)];
    engine::Sprite& sprite = pieces_[static_cast<std::size_t>(number)];
    if (!slide.done) {
        sprite.x = static_cast<std::int16_t>(sprite.x + slide.step_x);
        sprite.y = static_cast<std::int16_t>(sprite.y + slide.step_y);
        slide.x -= slide.step_x;
        slide.y -= slide.step_y;
        slide.done = slide.x == 0 && slide.y == 0;
    }
    tools_.sprites.show(sprite);
}

void FightBars::fill_health() {
    bool full = true;
    for (int side = 0; side < 2; ++side) {
        int& shown = shown_health_[static_cast<std::size_t>(side)];
        const int health = sight_.fighter(side).health;
        if (health > shown) shown = std::min(shown + std::max(health >> 5, 1), health);
        full = full && shown == health;
    }
    if (full) slides_[health_slide].done = true;
    show_health(0);
}

void FightBars::count_down() {
    if (seconds_ < 0) return;
    constexpr int normal_speed = 16;
    constexpr int long_second = 1440;  // 90 steps
    until_next_second_ -= normal_speed >> sight_.slowness();
    if (until_next_second_ >= 0) return;
    until_next_second_ = long_second;
    seconds_ = std::max(seconds_ - 1, 0);
}

void FightBars::show_all() {
    for (int side = 0; side < 2; ++side) {
        int& shown = shown_health_[static_cast<std::size_t>(side)];
        // It waits until a row of hits is over
        if (sight_.hits(1 - side) <= 1 && shown > sight_.fighter(side).health) --shown;
    }
    show_health(0);
    show_energy_of(0, energy_y);
    show_energy_of(1, energy_y);
    show_time();
    ++steps_;
}

void FightBars::show_health(int lower) {
    constexpr int health_y = 12;
    constexpr int guard_y = 20;
    for (const int side : {0, 1}) show_health_of(side, health_y + lower);
    for (const int side : {0, 1}) show_guard_of(side, guard_y + lower);
}

void FightBars::show_cell(engine::Sprite& cell, int side, int number, int y) {
    constexpr int width = 8;
    cell.x = static_cast<std::int16_t>(side == 0 ? 32 + number * width : 208 - number * width);
    cell.y = static_cast<std::int16_t>(y);
    cell.mirrored = side != 0;
    tools_.sprites.show(cell);
}

void FightBars::show_health_of(int side, int y) {
    constexpr int in_one_cell = 8;
    constexpr int in_one_bar = in_one_cell * cells_of_health;
    const int shown = shown_health_[static_cast<std::size_t>(side)];
    // What was lost blinks
    int parts = ((steps_ & 2) != 0 ? sight_.fighter(side).health : shown) >> 2;
    if (parts == 0 && shown > 0) parts = 1;
    parts = std::max(parts, 0);
    // Several bars lie one over the other, each with its own colour
    std::size_t bar = 0;
    for (; parts > in_one_bar; parts -= in_one_bar) ++bar;
    const int palette = first_health_palette + side;
    constexpr int bar_colour = 14;
    constexpr int colour_behind = 7;
    tools_.palettes.load_sprites({&data_.health_colours.at(bar + 1), 1}, palette * 16 + bar_colour);
    tools_.palettes.load_sprites({&data_.health_colours.at(bar), 1}, palette * 16 + colour_behind);
    const auto show = [&](int fill, int number) {
        engine::Sprite& cell = health_cells_[static_cast<std::size_t>(fill)];
        cell.palette = palette;
        show_cell(cell, side, number, y);
    };
    int number = 0;
    for (; number < cells_of_health && parts > in_one_cell; ++number, parts -= in_one_cell) show(in_one_cell, number);
    if (number < cells_of_health) show(parts, number);
    for (; number < cells_of_health; ++number) show(0, number);
}

void FightBars::show_guard_of(int side, int y) {
    constexpr int in_one_cell = 8;
    int parts = std::max(sight_.fighter(side).guard, 0) * 2;
    for (int number = 0; number < cells_of_guard; ++number, parts -= in_one_cell)
        show_cell(guard_cells_[static_cast<std::size_t>(std::clamp(parts, 0, in_one_cell))], side, number, y);
}

// First what is gathered for a wave, then what there is for a great attack
void FightBars::show_energy_of(int side, int y) {
    const FighterSight fighter = sight_.fighter(side);
    const auto show = [&](engine::Sprite& cell, int palette, int number) {
        constexpr int width = 16;
        cell.x = static_cast<std::int16_t>(side == 0 ? 24 + number * width : 216 - number * width);
        cell.y = static_cast<std::int16_t>(y);
        cell.mirrored = side != 0;
        cell.palette = palette;
        tools_.sprites.show(cell);
    };
    constexpr int full_charge = 16;
    constexpr int full_energy = 8;
    int number = 0;
    int charge = fighter.energy_flashes ? 0 : fighter.charge >> 4;
    for (; number < fighter.energy_cells && charge > 0; ++number, charge -= full_charge)
        show(charge_cells_[static_cast<std::size_t>(std::min(charge, full_charge - 1))], first_energy_palette, number);
    for (int energy = (fighter.energy >> 5) - number * full_energy; number < fighter.energy_cells; ++number, energy -= full_energy)
        show(energy_cells_[static_cast<std::size_t>(std::clamp(energy, 0, full_energy))], first_energy_palette + side, number);
}

void FightBars::show_time() {
    constexpr std::uint32_t first_place = tiles_at(0x7900);
    constexpr std::uint32_t second_place = tiles_at(0x7940);
    constexpr int endless_sign = 32;
    constexpr int left = 113;
    if (setup_.seconds < without_end) return;
    if (setup_.seconds < 0) {
        show_digit(endless_sign, first_place, left);
        return;
    }
    const bool red = seconds_ == 0 || (seconds_ <= setup_.seconds >> 2 && (steps_ & 2) != 0);
    const int first_digit = red ? 22 : 12;
    show_digit(first_digit + seconds_ / 10, first_place, left);
    show_digit(first_digit + seconds_ % 10, second_place, left + 7);
}

void FightBars::show_digit(int variant, std::uint32_t place, int x) {
    engine::Sprite digit = sprite_of({bar_picture(variant), place, digits_order, 3, clock_palette, x, 11});
    tools_.animator.step(digit);
    tools_.sprites.show(digit);
}

void FightBars::say_time_is_over() {
    if (busy_) return;
    constexpr int steps = 120;
    tools_.stage.start(std::make_unique<TimeOverSign>(tools_, effects_, *this));
    tools_.stage.start(std::make_unique<SignFlash>(tools_, effects_));
    busy_ = true;
    sign_left_ = steps;
}

void FightBars::flash(int side) { tools_.stage.start(std::make_unique<EnergyFlash>(tools_, side)); }

bool StandingBars::step(const Input&) {
    if (sight_.paused()) {
        is_kept_ = false;
        return true;
    }
    if (is_kept_) {
        tools_.sprites.show_again(kept_);
    } else {
        using Bars = FightBars;
        for (const auto piece : {Bars::name, Bars::other_name, Bars::face, Bars::other_face, Bars::frame, Bars::other_frame, Bars::clock, Bars::badge, Bars::energy_start,
                                 Bars::energy_end, Bars::other_badge, Bars::other_energy_end, Bars::other_energy_start})
            tools_.sprites.show(bars_.pieces_[piece]);
    }
    kept_ = tools_.sprites.keep(in_front, behind);
    is_kept_ = true;
    return true;
}

bool TimeOverSign::step(const Input&) {
    constexpr int time = 66;
    constexpr int over = 67;
    constexpr int over_comes = 40;
    if (--bars_.sign_left_ < 0) {
        bars_.sign_left_ = 0;
        return false;
    }
    effects_.show_for(FightEffects::Owner::sign, bars_.sign_left_ > over_comes ? time : over, {}, {120, 80});
    if (bars_.sign_left_ == over_comes) {
        tools_.stage.start(std::make_unique<SignFlash>(tools_, effects_));
        bars_.busy_ = false;
    }
    return true;
}

EnergyFlash::EnergyFlash(const ScreenTools& tools, int side) : tools_(tools), side_(side) {
    constexpr int ready_sound = 106;
    tools_.sound.start_effect(ready_sound);
    for (int i = 0; i < 16; ++i) own_[static_cast<std::size_t>(i)] = tools_.palettes.sprite_colour((first_energy_palette + side_) * 16 + i);
}

bool EnergyFlash::step(const Input&) {
    constexpr int white_steps = 2;
    constexpr int badge_colours = 13;
    constexpr engine::Colour white = 0x7fff;
    static constexpr std::array<engine::Colour, 15> all_white{white, white, white, white, white, white, white, white, white, white, white, white, white, white, white};
    static constexpr std::array<engine::Colour, 3> reds{31, 23, 15};
    const int palette = (first_energy_palette + side_) * 16;
    const int badge_palette = (first_badge_palette + side_) * 16 + badge_colours;
    if (++steps_ <= white_steps) {
        tools_.palettes.load_sprites(all_white, palette + 1);
        tools_.palettes.load_sprites(std::span(all_white).first(reds.size()), badge_palette);
        return true;
    }
    tools_.palettes.load_sprites(own_, palette);
    tools_.palettes.load_sprites(reds, badge_palette);
    return false;
}

}  // namespace game
