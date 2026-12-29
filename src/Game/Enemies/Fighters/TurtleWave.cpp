#include "Game/Enemies/Fighters/TurtleWave.hpp"

#include "Game/Things/PlacedState.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int waves = 5;  // the animation of all of it
constexpr int gathers = 5;
constexpr int is_let_go = 8;
constexpr int short_ray = 0;  // the next one flies, the one after it goes out
constexpr int long_ray = 9;
constexpr int hums = 310;  // sounds
constexpr int roars = 313;

bool still_sends(const ThingState* who) { return who != nullptr && static_cast<const PlacedState*>(who)->more().stands_firm; }
}  // namespace

bool TurtleWaveLight::enter() {
    const engine::AnimationName colours{waves, static_cast<std::uint8_t>(power_ == WavePower::wide_beam ? 13 : 5)};
    begin_as_shot();
    if (!give_picture(30, colours)) return false;
    around_.pictures().load_colours(colours, me().sprite.palette);
    me().sprite.show({waves, gathers});
    me().timer = static_cast<std::int16_t>(power_);
    me().flags.goes_through = me().flags.is_still = me().flags.never_falls = me().flags.stays_when_far = true;
    return true;
}

void TurtleWaveLight::begin_ray(int variant, int strike_number, int shake) {
    me().sprite.variant = static_cast<std::uint8_t>(variant);
    me().timer = 12;
    around_.shake(shake);
    strike(strike_number);
}

void TurtleWaveLight::let_go(ThingState& who) {
    around_.flash();
    switch (power_) {
        case WavePower::short_one: return begin_ray(short_ray, 107, 5);
        case WavePower::longer: return begin_ray(long_ray, 108, 6);
        case WavePower::beam:
        case WavePower::wide_beam: break;
    }
    around_.make(std::make_unique<TurtleWave>(around_, who, power_ == WavePower::wide_beam));
    me().vanish();
}

void TurtleWaveLight::fly_away(const ThingState& who, int speed) {
    ++me().sprite.variant;
    me().flags.repeats = true;
    me().flags.is_still = false;
    me().speed.x = static_cast<std::int16_t>(me().ahead(speed));
    me().place = {who.place.x + me().ahead(0x1c00), who.place.y - 0x500};
}

void TurtleWaveLight::behave() {
    ThingState* const who = owner();
    if (who == nullptr) {
        me().flags.gone = true;
        return;
    }
    if (!still_sends(who)) return me().vanish();
    const int variant = me().sprite.variant;
    ++me().count;
    switch (variant) {
        case gathers:
            me().flags.looks_left = who->flags.looks_left;
            me().flags.repeats = true;
            me().place = who->place;
            if (who->timer % 8 == 0) around_.play(hums);
            if (who->timer <= 0) me().sprite.variant = is_let_go;
            return;
        case is_let_go:
            me().flags.looks_left = who->flags.looks_left;
            me().place = who->place;
            if (me().flags.ended) let_go(*who);
            return;
        case short_ray:
        case long_ray:
            me().place = {who->place.x + me().ahead(0x8200), who->place.y};
            if (me().flags.ended) fly_away(*who, variant == short_ray ? 0x4a0 : 0x800);
            return;
        case short_ray + 1:
        case long_ray + 1:
            if (--me().timer != 0) return;
            ++me().sprite.variant;
            me().flags.repeats = false;
            me().speed.x >>= 2;
            return;
        case long_ray + 2:
            if (me().count % 8 == 0) me().flags.has_struck = false;
            [[fallthrough]];
        default:
            if (me().flags.ended) me().flags.gone = true;
    }
}

TurtleWave::Looks TurtleWave::looks_of(bool is_wide, Part part) {
    const auto later = static_cast<std::uint8_t>(part);
    const auto from = [later](int end, int middle) { return Looks{static_cast<std::uint8_t>(end + later), static_cast<std::uint8_t>(middle + later)}; };
    return is_wide ? from(14, 17) : from(20, 23);
}

void TurtleWave::show(Part part) {
    part_ = part;
    end_.variant = looks_of(is_wide_, part).end;
    middle_.variant = looks_of(is_wide_, part).middle;
}

bool TurtleWave::enter() {
    constexpr Body::Pair from{16, -4};
    begin_as_shot();
    if (!give_picture(36, {waves, gathers})) return false;
    for (ThingSprite* const sprite : {&end_, &middle_}) {
        const std::uint32_t tiles = me().sprite.tiles + (sprite == &end_ ? 0 : 0x300);
        sprite->set_up(tiles, 9, {waves, 23}, me().sprite.palette, {.priority = 2, .keeps_colours = true});
    }
    show(Part::begins);
    me().flags.goes_through = me().flags.is_still = me().flags.stays_when_far = me().flags.no_hits = me().flags.never_falls = true;
    // It does not move by itself: here its speed only says how far it begins before the one who sends it, in pixels
    me().set_speed(me().ahead(from.x), from.y);
    start_x_ = (maker()->place.x >> 8) + me().speed.x;
    me().place.y = maker()->place.y + me().speed.y * parts_of_pixel;
    me().set_picture_box(ThingState::strike_box, {0, -16, 16, 16});
    me().charge = static_cast<std::int8_t>(is_wide_ ? WavePower::wide_beam : WavePower::beam);
    me().count = is_wide_ ? 46 : 40;
    around_.shake(is_wide_ ? 4 : 3);
    strike(is_wide_ ? 110 : 109);
    around_.play(roars);
    around_.flash();
    return true;
}

void TurtleWave::behave() {
    constexpr int piece = 16;
    constexpr int longest = 7;
    const ThingState* const who = owner();
    if (!still_sends(who)) return me().vanish();
    if (me().timer == 8) {
        me().flags.repeats = true;
        me().flags.no_hits = false;
        show(Part::flows);
    }
    if (part_ == Part::ends && me().flags.ended) return me().vanish();
    if (part_ == Part::flows && me().timer >= me().count + 8) {
        me().flags.ended = me().flags.repeats = false;
        show(Part::ends);
    }
    if (me().timer > 3 && length_ < longest && me().timer % 2 == 0) {
        ++length_;
        me().set_picture_box(ThingState::strike_box, {-length_ * piece, -16, length_ * piece, 16});
        me().flags.no_hits = false;
    }
    start_x_ = (who->place.x >> 8) + me().speed.x;
    me().place.x = (start_x_ + (me().flags.looks_left ? piece - length_ * piece : (length_ + 1) * piece)) * parts_of_pixel;
    me().place.y = who->place.y + me().speed.y * parts_of_pixel;
    if (++me().timer % 8 != 0) return;
    around_.shake(is_wide_ ? 4 : 3);
    if (is_wide_ || part_ != Part::ends) me().flags.has_struck = false;
}

void TurtleWave::draw() {
    constexpr int piece = 32;
    animate(end_);
    animate(middle_);
    const auto show_part = [this](int from_start, ThingSprite& sprite) { show_at({(start_x_ + me().ahead(from_start)) * parts_of_pixel, me().place.y}, sprite); };
    show_part(0, end_);
    if (me().timer <= 4 && part_ == Part::begins && !is_wide_) return;
    end_.flags.mirrored = !end_.flags.mirrored;
    for (int i = 1; i < length_; ++i) {
        show_part(i * piece - 8, middle_);
        if (me().flags.looks_left ? middle_.x < -32 : middle_.x > 272) return;
    }
    show_part(std::max(length_, 1) * piece + 16, end_);
}

}  // namespace game
