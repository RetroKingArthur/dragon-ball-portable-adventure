#include "Game/Things/Props/EnemyMaker.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Saving/Save.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>

namespace game {

void Maker::be_there_unseen() {
    look_at_player();
    it().flags.belongs_to_scene = it().flags.hidden = it().flags.is_still = it().flags.goes_through = it().flags.no_hits = it().flags.never_falls = true;
}

Body::Pair Maker::way_from(Side side) {
    constexpr int right_of_screen = 256;
    constexpr int outside = 16;
    const Body::Pair to_camera{around_.camera().x - (it().place.x >> 8), around_.camera().y - (it().place.y >> 8)};
    if (side == Side::left_or_right) side = chance(2) != 0 ? Side::right : Side::left;
    switch (side) {
        case Side::right: return {right_of_screen + to_camera.x, 0};
        case Side::left: return {to_camera.x - outside, 0};
        case Side::top: return {0, to_camera.y - outside};
        default: return {};
    }
}

void Maker::keep(PlacedState* made) {
    if (const auto free = std::ranges::find(made_, nullptr); free != made_.end()) *free = made;
}

bool Maker::has_some() const {
    return std::ranges::any_of(made_, [](const PlacedState* one) { return one != nullptr; });
}

bool EnemyMaker::enter() {
    set_up();
    be_there_unseen();
    start(&EnemyMaker::wait, 0);
    it().timer = static_cast<std::int16_t>(delay());  // the first one comes at once
    return true;
}

void EnemyMaker::wait() {
    const LevelState::Flags& flags = around_.level().flags;
    if (!flags.most_stop && !flags.everybody_stops && ((place().flags & only_while_closed) == 0 || flags.is_closed) && is_time()) make();
    count();
}

bool EnemyMaker::is_time() {
    const auto beaten_now = around_.beaten();
    const std::array<int, 3> needed{place().extra[7], place().extra[6], place().extra[4]};
    for (std::size_t i = 0; i < needed.size(); ++i)
        if (static_cast<std::int16_t>(beaten_now[i]) < needed[i]) return false;
    if (there_now() >= at_once() || ++it().timer < delay()) return false;
    it().timer = 0;
    return somebody_is_near();
}

bool EnemyMaker::somebody_is_near() {
    const auto& [x, y, width, height] = place().area;
    if (width == 0 && height == 0) return true;
    const auto is_near = [&](const ThingState& who) { return who.shows_in((it().place.x >> 8) + x, (it().place.y >> 8) + y, width, height); };
    const ThingState* const shield = around_.find(player().shield);
    return is_near(opponent()) || (shield != nullptr && is_near(*shield));
}

void EnemyMaker::make() {
    if (came() >= total()) return;
    const Body::Pair way = way_from(static_cast<Side>(place().extra[5]));
    constexpr std::uint32_t own_flags = 0xffff00;
    ThingPlace what{.kind = place().extra[3], .variant = it().variant, .level = it().level, .colour = place().colour, .x = it().place.x >> 8,
                    .y = (it().place.y >> 8) + way.y, .start_x = way.x, .flags = (place().flags & own_flags) | inherited_flags()};
    if ((place().flags & gives_area) != 0) what.area = place().area;
    PlacedState* const made = around_.place(what);
    if (made == nullptr) return;
    ++there_now();
    ++came();
    keep(made);
}

void EnemyMaker::count() {
    if (place().list == 0) it().flags.stays_when_far = false;
    if (has_some()) it().flags.stays_when_far = true;
    forget_gone([&](const PlacedState& one) {
        --there_now();
        if (comes_again(one))
            --came();
        else
            ++beaten();
    });
    if (beaten() < total()) return;
    it().flags.gone = true;
    it().health = 0;
}

bool WaveMaker::enter() {
    constexpr Area arena{32, 16, 448, 248};
    set_up();
    be_there_unseen();
    start(&WaveMaker::wait, 0);
    around_.whole_level().camera_limits().add_now(arena);
    around_.whole_level().movement_limits().add_now(arena);
    return true;
}

const std::vector<Wave>& WaveMaker::waves() { return around_.data().waves(around_.level().mode.on_the_clock).all; }

void WaveMaker::wait() {
    constexpr int longest = 159;
    constexpr int at_once = 200;
    constexpr int most = 5;
    const LevelState::Flags& flags = around_.level().flags;
    if (!flags.most_stop && !flags.everybody_stops) {
        if (strong_ones() == 0) ++it().timer;
        if (++it().timer > longest) {
            const Wave& wave = waves().at(static_cast<std::size_t>(row()));
            it().timer = wave.next_comes_at_once && !wave.has_helpers ? at_once : 0;
            if (there_now() < most) make();
        }
    }
    count();
}

void WaveMaker::make() {
    const Wave* wave = &waves().at(static_cast<std::size_t>(row()));
    // Nobody else comes until all have gone, but helpers do as long as a strong one is there
    const bool is_helper = wave->has_helpers && there_now() != 0;
    if (is_helper) {
        if (strong_ones() == 0) return;
        wave = &around_.data().waves(around_.level().mode.on_the_clock).helpers.at(static_cast<std::size_t>(helper_set_)).at(static_cast<std::size_t>(helper_));
    }
    if (wave->is_end) {
        if (!around_.pose_player(0, 0)) return;
        around_.save().map_start = 1;
        player().level = -1;
        around_.cheer_if_done();
        return;
    }
    PlacedState* const made = place_one(*wave);
    if (made == nullptr) return;
    if (wave->is_strong) {
        ++strong_ones();
        made->more().counts_for_row = true;
    }
    if (wave->has_helpers) ++helper_set_;
    if (is_helper)
        helper_ = (helper_ + 1) % 4;
    else
        ++row();
    ++there_now();
    ++came();
    keep(made);
}

PlacedState* WaveMaker::place_one(const Wave& wave) {
    const auto is = [&](PlacedKind kind) { return wave.kind == static_cast<int>(kind); };
    const bool is_flying_robot = is(PlacedKind::robot) && wave.variant == 6;
    const bool begins_inside = is_flying_robot || (is(PlacedKind::robot) && (wave.flags & 0x2000) != 0) || (is(PlacedKind::bat) && wave.variant == 0);
    Body::Pair way = way_from(static_cast<Side>(wave.side));
    if (begins_inside && way.x != 0) {
        constexpr int inside = 72;
        // The one that comes from the right begins further to the left
        const bool from_right = way.x + (it().place.x >> 8) > around_.camera().x;
        way = {way.x + (from_right ? -inside : inside), 48};
    }
    if (is_flying_robot) way.y += 32;
    if (is(PlacedKind::pterosaur) || is(PlacedKind::bat) || is(PlacedKind::air_car) || is(PlacedKind::drone) || (is(PlacedKind::imp) && wave.variant == 2)) {
        constexpr int below_top = 44;
        way.y = around_.camera().y - (it().place.y >> 8) + below_top;
    }
    return around_.place({.kind = wave.kind, .variant = wave.variant, .level = wave.level, .colour = wave.colour, .x = it().place.x >> 8, .y = (it().place.y >> 8) + way.y,
                          .start_x = static_cast<std::int16_t>(way.x), .flags = wave.flags | inherited_flags()});
}

void WaveMaker::count() {
    forget_gone([&](const PlacedState& one) {
        --there_now();
        if (one.more().counts_for_row) --strong_ones();
        strong_ones() = std::max(strong_ones(), std::int8_t{0});
        if (comes_again(one))
            --came();
        else
            ++beaten();
    });
}

}  // namespace game
