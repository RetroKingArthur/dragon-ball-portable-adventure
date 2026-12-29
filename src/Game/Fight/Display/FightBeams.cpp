#include "Game/Fight/Display/FightBeams.hpp"

#include "Engine/Core/Maths/Sine.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int layer = 2;
constexpr engine::Display::Place layer_place{.tiles = 0, .map = 3, .priority = 1};

// The point `centre` of the map (as far from its left as from its upper edge) is seen at `place`, and the map is turned around it
engine::Display::Turn turned(int angle, FightCamera::Place place, int centre) {
    using engine::full_turn;
    const auto wave = engine::sine_wave();
    const auto at = [&](int where) { return wave[static_cast<std::size_t>(where)] >> 6; };
    const int sine = at(angle);
    const int cosine = at(angle + full_turn / 4);
    const int back_sine = at(full_turn - angle);
    const int back_cosine = at(angle == 0 ? full_turn / 4 : full_turn + full_turn / 4 - angle);
    const int x = sine * centre;
    const int y = (256 - cosine) * centre;
    return {.x_by_pixel = cosine,
            .x_by_line = sine,
            .y_by_pixel = -sine,
            .y_by_line = cosine,
            .x = -place.x * back_cosine + place.y * back_sine - ((x * back_cosine - y * back_sine) >> 8) - back_sine * centre,
            .y = -place.x * back_sine - place.y * back_cosine - ((y * back_cosine + x * back_sine) >> 8) + back_cosine * centre};
}

}  // namespace

FightBeams::FightBeams(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightCamera& camera)
    : tools_(tools), data_(data), sight_(sight), camera_(camera) {}

void FightBeams::begin() { tools_.display.place_turned(layer, layer_place, true); }

bool FightBeams::step(const Input&) {
    map_ = {};
    if (beams_.empty()) {
        constexpr int seen_rows = 21;
        if (steps_ != 0) show_map(seen_rows);
        steps_ = 0;
        return true;
    }
    const bool other = beams_.size() == most && (steps_ & 2) != 0;
    ++steps_;
    tools_.display.place_turned(layer, layer_place, false);
    const Beam& beam = beams_[other ? 1 : 0];
    if (beam.kind == light_from_above)
        show_light(beam);
    else
        show(beam);
    return true;
}

FightCamera::Place FightBeams::place_of(const Beam& beam) const {
    const FighterSight fighter = sight_.fighter(beam.side);
    const Shakes::Jump jump = data_.shakes.jump(fighter.shake, fighter.shake_left);
    return {(fighter.x >> 8) + beam.from.x + jump.x - camera_.place().x, (fighter.y >> 8) + beam.from.y + jump.y - camera_.place().y};
}

int FightBeams::start_of(const BeamKind& kind, const Beam& beam) const {
    return kind.level ? data_.beams.times(*kind.level, sight_.fighter(beam.side).character).start : 0;
}

const BeamPhase* FightBeams::phase_of(const BeamKind& kind, const Beam& beam) const {
    const auto end = [&](const BeamPhase& phase) {
        if (!phase.column) return phase.add;
        const BeamTimes& times = data_.beams.times(*kind.level, sight_.fighter(beam.side).character);
        const int time = *phase.column == 0 ? times.start : *phase.column == 1 ? times.steady : times.end;
        return (time + phase.add) * phase.times;
    };
    const auto found = std::ranges::find_if(kind.phases, [&](const BeamPhase& phase) { return phase.endless || beam.age < end(phase); });
    return found == kind.phases.end() ? nullptr : &*found;
}

void FightBeams::show(const Beam& beam) {
    const BeamKind& kind = data_.beams.kind(beam.kind);
    const BeamPhase* const phase = phase_of(kind, beam);
    if (phase == nullptr && !kind.goes_blank) return;
    int centre = kind.centre;
    if (phase != nullptr) {
        int length = beam.age - start_of(kind, beam) + phase->longer;
        if (phase->doubled) length *= 2;
        const auto turns = static_cast<int>(phase->looks.size()) * phase->every;
        const int turn = ((phase->turns_by_age ? beam.age : length) % turns + turns) % turns / phase->every;
        const BeamPhase::Look& look = phase->looks[static_cast<std::size_t>(turn)];
        look.pattern->draw(map_, phase->fixed_length.value_or(length));
        picture_ = look.picture;
        centre = phase->centre.value_or(centre);
        constexpr int longest_shake = 15;
        if (phase->shake) camera_.shake_for(*phase->shake, length & longest_shake);
    }
    if (picture_ != nullptr) tools_.display.load_turned_tiles(layer, picture_->tiles, (kind.colours_of != nullptr ? kind.colours_of : picture_)->colours);
    show_map();
    tools_.display.turn(layer, turned(beam.angle, place_of(beam), centre));
}

// It gets wider, stays, and then goes dark. It ends below the feet of the one who called it.
void FightBeams::show_light(const Beam& beam) {
    constexpr int begins = 11;
    constexpr int ends = 60;
    constexpr int half_width = 60;
    constexpr int brightest = 7;
    constexpr int light = 1 << layer;
    constexpr int all_others = 0x3b;
    const FightCamera::Place place = place_of(beam);
    if (beam.age < begins || place.y > engine::Display::lines) return;
    engine::Display& display = tools_.display;
    picture_ = &data_.beams.light();
    const bool is_over = beam.age >= ends;
    if (!is_over) {
        constexpr int whole_screen = 240;
        constexpr int narrower_by = 6;
        const int narrower = std::max(21 - beam.age, 0) * narrower_by;
        display.open_window({.left = std::max(place.x - half_width + narrower, 0),
                             .top = 0,
                             .right = std::min(place.x + half_width - narrower, whole_screen),
                             .bottom = engine::Display::lines,
                             .inside = {.layers = 0x1f, .effects = true},
                             .outside = {.layers = 0x1f & ~light, .effects = false}});
        // Its upper edge is four rows high. When that is above the screen, a row of it is left out.
        constexpr int edge_rows = 4;
        const int top = (place.y >> 3) - 3;
        int row = std::max(top, 0);
        const auto fill = [&](int count, int tile) {
            std::ranges::fill_n(map_.cells.begin() + row * BeamMap::side, count * BeamMap::side, static_cast<std::uint8_t>(tile));
        };
        for (int i = top < 0 ? 1 : top; i < 20; ++i, ++row) {
            if (i - top >= edge_rows) {
                fill(21 - i, 1);
                break;
            }
            fill(1, 2 + i - top);
        }
    }
    display.mix_layers(light, all_others, {.front = is_over ? 0 : std::clamp(ends - beam.age, 0, brightest), .behind = 16});
    display.set_fade(8);  // not used by this effect
    display.load_turned_tiles(layer, picture_->tiles, picture_->colours);
    show_map();
    display.turn(layer, {.y = is_over ? 0 : place.y & 3});
}

void FightBeams::show_map(int rows) { tools_.display.show_turned_map(layer, map_.cells, rows); }

}  // namespace game
