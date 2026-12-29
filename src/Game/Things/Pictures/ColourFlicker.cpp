#include "Game/Things/Pictures/ColourFlicker.hpp"

namespace game {
namespace {
int palette_of(const ThingState& thing) { return thing.sprite.palette & 15; }
}  // namespace

ColourFlicker::ColourFlicker(Surroundings& around, const ThingState& thing, const Flicker& how, Kind kind)
    : around_(around), thing_(around.name_of(thing)), palette_(palette_of(thing)), how_(how), kind_(kind) {
    if (kind == Kind::until_stopped) around.pictures().flickers(palette_) = {.runs = true, .has_to_end = around.pictures().flickers(palette_).has_to_end};
}

ColourFlicker::~ColourFlicker() {
    if (kind_ == Kind::until_stopped) around_.pictures().flickers(palette_).runs = false;
}

void ColourFlicker::load(std::size_t row) {
    const Flicker::Row& now = how_.rows.at(row);
    if (now.kept)
        around_.pictures().load_kept_colours(*now.kept, palette_);
    else
        around_.pictures().load_colours(now.colours_of, palette_);
}

bool ColourFlicker::step(const Input&) {
    const std::size_t last = how_.rows.size() - 1;
    if (const ThingState* const thing = around_.find(thing_); thing == nullptr || thing->flags.gone) {
        load(last);
        return false;
    }
    if (how_.rows[row_].steps != ++time_) return true;
    time_ = 0;
    ++row_;
    if (bool& has_to_end = around_.pictures().flickers(palette_).has_to_end; kind_ == Kind::until_stopped && has_to_end) {
        has_to_end = false;
        load(last);
        return false;
    }
    if (row_ == last && !how_.ends) row_ = 0;
    load(row_);
    return row_ != last;
}

void flicker(Surroundings& around, const ThingState& thing, const Flicker& how, ColourFlicker::Kind kind) {
    if (kind == ColourFlicker::Kind::until_stopped && around.pictures().flickers(palette_of(thing)).runs) return;
    around.add(std::make_unique<ColourFlicker>(around, thing, how, kind));
}

void stop_flicker(Surroundings& around, const ThingState& thing) {
    if (auto& state = around.pictures().flickers(palette_of(thing)); state.runs) state.has_to_end = true;
}

}  // namespace game
