#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

#include <utility>

namespace game {
namespace {

constexpr int none = -1;
constexpr int row_lasts = 15;
constexpr int behind = 7;
constexpr std::uint32_t blow_ends = found::breaks_guard | found::has_hit | found::blow_is_over;

}  // namespace

bool Blows::start(Fighter& me, int what) {
    switch (what) {
        case act::strike: start_strike(me); return true;
        case act::strike_in_air: start_strike_in_air(me); return true;
        case act::hold_out: start_hold_out(me); return true;
        case act::hold_out_in_air: start_hold_out_in_air(me); return true;
        case act::fail:
        case act::fail_in_air:
        case act::end_blow:
        case act::end_blow_in_air: me.state = what; return true;
        case act::appear_behind:
            me.state = what;
            me.counter = 5;
            return true;
        default: return false;
    }
}

bool Blows::step(Fighter& me) {
    switch (me.state) {
        case act::strike: step_strike(me); return true;
        case act::strike_in_air: step_strike_in_air(me); return true;
        case act::fail: step_fail(me); return true;
        case act::fail_in_air: step_fail_in_air(me); return true;
        case act::hold_out: step_hold_out(me); return true;
        case act::hold_out_in_air: step_hold_out_in_air(me); return true;
        case act::end_blow: step_end_blow(me); return true;
        case act::end_blow_in_air: step_end_blow_in_air(me); return true;
        case act::appear_behind: step_appear_behind(me); return true;
        default: return false;
    }
}

int Blows::choose_row(const Fighter& me, const FighterSheet::Blows& blows) {
    using Row = FighterSheet::Row;
    const auto has = [&](Row row) { return blows.at(row).at(static_cast<std::size_t>(me.row_steps[row])) != FighterSheet::no_blow; };
    if (me.wants(order::strike_forward)) {
        if (me.wants(order::strike_up) && has(Row::up)) return Row::up;
        if (has(Row::forward)) return Row::forward;
    }
    if (me.wants(order::strike_down) && has(Row::down)) return Row::down;
    if (me.wants(order::strike_back) && has(Row::back)) return Row::back;
    if (me.wants(order::strike_up) && has(Row::up)) return Row::up;
    return me.wants(order::strike) && has(Row::plain) ? static_cast<int>(Row::plain) : none;
}

void Blows::begin_blow(Fighter& me, int state, const FighterSheet::Blows& blows, int row) {
    int& next = me.row_steps[static_cast<std::size_t>(row)];
    FighterMoves::take_place_of_picture(me);
    me.state = state;
    moves_.show_special(me, blows.at(static_cast<std::size_t>(row)).at(static_cast<std::size_t>(next)));
    me.begin_animation_anew();
    ++next;
    me.shown.variant = 0xff;  // so that its move begins
    me.attacks = true;
    me.remembered = 0;
}

void Blows::start_strike(Fighter& me) {
    const FighterSheet::Blows& blows = moves_.sheet(me).blows;
    const int row = choose_row(me, blows);
    if (row != none) {
        begin_blow(me, act::strike, blows, row);
        me.y = FighterMoves::floor_y;
        swing(me);
        cry(me, blows, row);
        return;
    }
    if (me.wants(order::back)) moves_.start(me, act::guard);
    if (me.state == act::strike || me.state == act::storm || me.state == act::end_blow) return moves_.start(me, act::end_blow);
    if (me.row_left == 0) me.row_left = row_lasts;
    FighterMoves::take_place_of_picture(me);
    moves_.start(me, act::stand);
}

void Blows::start_strike_in_air(Fighter& me) {
    const FighterSheet::Blows& blows = moves_.sheet(me).blows_in_air;
    const int row = choose_row(me, blows);
    if (row != none) {
        begin_blow(me, act::strike_in_air, blows, row);
        cry(me, blows, row);
        return;
    }
    if (me.state == act::strike_in_air) {
        me.state = act::end_blow_in_air;
        return;
    }
    if (me.row_left == 0) me.row_left = row_lasts;
    moves_.start(me, act::fall);
}

void Blows::swing(const Fighter& me) const {
    constexpr int first = 300;
    constexpr int second = 301;
    constexpr int at_somebody_struck = 302;
    const int other = moves_.other(me).state;
    if (other == act::be_struck || other == act::be_struck_in_air) return moves_.sound(at_somebody_struck);
    bool& takes_first = moves_.moment().swings_first;
    moves_.sound(takes_first ? first : second);
    takes_first = !takes_first;
}

void Blows::cry(const Fighter& me, const FighterSheet::Blows& blows, int row) const {
    const FighterSheet& sheet = moves_.sheet(me);
    if (sheet.voices.blows.empty()) return;
    const auto at = static_cast<std::size_t>(row);
    if (blows.at(at).at(static_cast<std::size_t>(me.row_steps[at])) == FighterSheet::no_blow) return moves_.sound(sheet.voices.last_blow);
    bool& takes_second = moves_.moment().cries_second;
    moves_.sound(sheet.voices.blows.at(takes_second ? 1 : 0));
    takes_second = !takes_second;
}

void Blows::remember(Fighter& me) {
    me.row_left = row_lasts;
    if (me.wants(order::strike)) me.remembered = me.orders;
}

void Blows::strike_again(Fighter& me, int what) {
    me.orders = me.remembered;
    moves_.start(me, what);
}

void Blows::recoil(Fighter& me) {
    constexpr int spark = 12;
    constexpr int dust = 13;
    constexpr int dust_ahead = 14;
    const int behind_him = moves_.shape(me).left * me.direction();
    if (me.has(found::breaks_guard)) {
        me.begin(moves_.speeds(FighterSheets::after_broken_guard));
        moves_.effect_at_feet(dust_ahead, me, FighterMoves::Turned::against_him, behind_him);
        moves_.effect_at_feet(dust, me, FighterMoves::Turned::as_he);
        FighterMoves::clear_row(me);
    } else if (me.has(found::blow_is_over)) {
        me.begin(moves_.speeds(FighterSheets::after_blow));
        moves_.effect_at_feet(spark, me, FighterMoves::Turned::as_he, behind_him);
    }
}

void Blows::step_strike(Fighter& me) {
    remember(me);
    recoil(me);
    if (me.has(found::has_hit) && (me.move()->meaning & box::throws_up) != 0) {
        moves_.start(me, act::appear_behind);
    } else if (me.has(blow_ends)) {
        if (me.remembered != 0) {
            me.orders = std::exchange(me.remembered, 0);
            moves_.start(me, act::strike);
        } else {
            moves_.start(me, act::end_blow);
        }
    } else if (me.has(found::blow_was_weaker)) {
        moves_.start(me, act::fail);
    } else if (me.has(found::guard_was_hit)) {
        moves_.start(me, act::hold_out);
    } else if (me.has(found::is_hit)) {
        moves_.be_struck(me);
    } else {
        me.attacks = true;
        if (me.has(found::blow_goes_on)) return;
    }
    if (moves_.animate(me)) return;
    FighterMoves::take_place_of_picture(me);
    me.row_left = 0;
    moves_.start(me, act::stand);
    moves_.animate(me);
}

void Blows::step_strike_in_air(Fighter& me) {
    remember(me);
    if (me.has(found::is_hit)) {
        moves_.be_struck_from_air(me);
        me.is_hovering = false;
    } else if (me.on_floor()) {
        moves_.land(me);
        me.is_hovering = false;
        FighterMoves::clear_row(me);
    } else if (me.has(found::guard_was_hit)) {
        moves_.start(me, act::hold_out_in_air);
        me.is_hovering = false;
    } else if (me.has(found::blow_was_weaker)) {
        moves_.start(me, act::fail_in_air);
    } else if (me.has(blow_ends)) {
        if (me.remembered != 0) {
            me.orders = std::exchange(me.remembered, 0);
            moves_.start(me, act::strike_in_air);
        } else {
            moves_.start(me, act::end_blow_in_air);
        }
    } else {
        if (--me.counter > 0) {
            if ((me.y - moves_.other(me).y) >> 8 < 0)
                me.counter = 0;
            else
                me.speed_y -= me.change_y;
        }
        me.attacks = true;
        if (me.has(found::both_reach | found::meets_blow | found::blow_goes_on)) me.moves_by_itself = true;
        if (me.has(found::blow_goes_on)) return;
    }
    if (moves_.animate(me)) return;
    moves_.start(me, me.is_hovering ? act::hover : act::fall);
    moves_.animate(me);
}

void Blows::end_on_ground(Fighter& me) {
    if (moves_.animate(me)) return;
    me.row_left = row_lasts;
    moves_.start(me, act::stand);
    FighterMoves::take_place_of_picture(me);
    moves_.animate(me);
}

void Blows::step_fail(Fighter& me) {
    remember(me);
    if (me.has(found::guard_was_hit))
        moves_.start(me, act::hold_out);
    else if (me.has(found::is_hit))
        moves_.be_struck(me);
    end_on_ground(me);
}

void Blows::step_end_blow(Fighter& me) {
    remember(me);
    if (me.has(found::guard_was_hit))
        moves_.start(me, act::hold_out);
    else if (me.has(found::is_hit))
        moves_.be_struck(me);
    else if (me.remembered != 0)
        strike_again(me, act::strike);
    if (me.power > 0) me.attacks = true;
    end_on_ground(me);
}

void Blows::fall_on(Fighter& me) {
    me.change_y = me.speeds->change_y;
    me.is_hovering = false;
    moves_.start(me, act::fall);
}

void Blows::step_fail_in_air(Fighter& me) {
    remember(me);
    if (me.has(found::is_hit))
        moves_.be_struck_from_air(me);
    else if (me.has(found::guard_was_hit))
        moves_.start(me, act::hold_out_in_air);
    else if (me.on_floor())
        moves_.land(me);
    if (moves_.animate(me)) return;
    if (me.remembered != 0)
        strike_again(me, act::strike_in_air);
    else
        fall_on(me);
    moves_.animate(me);
}

void Blows::step_end_blow_in_air(Fighter& me) {
    remember(me);
    if (me.on_floor())
        moves_.land(me);
    else if (me.has(found::is_hit))
        moves_.be_struck_from_air(me);
    // Also after he has landed or was struck
    if (me.has(found::guard_was_hit))
        moves_.start(me, act::hold_out_in_air);
    else if (me.remembered != 0)
        strike_again(me, act::strike_in_air);
    if (moves_.animate(me)) return;
    fall_on(me);
    moves_.animate(me);
}

void Blows::start_hold_out(Fighter& me) {
    constexpr int variant = 30;
    FighterMoves::take_place_of_picture(me);
    me.state = act::hold_out;
    moves_.show(me, variant);
    me.begin_animation_anew();
    me.remembered = 0;
    me.moves_when_still = true;
    me.begin(moves_.speeds(FighterSheets::holds_out));
}

void Blows::step_hold_out(Fighter& me) {
    me.sprite.order = behind;
    me.moves_when_still = true;
    if (me.wants(order::strike)) me.remembered = me.orders;
    if (me.has(found::is_hit)) moves_.be_struck(me);
    if (moves_.moment().stands_still) {
        if (!me.sprite.ended && !moves_.animate(me)) me.sprite.ended = true;
        return;
    }
    if (me.remembered != 0) {
        me.orders = std::exchange(me.remembered, 0);
        moves_.start(me, act::strike);
        me.begin(moves_.speeds(FighterSheets::still));
    } else {
        moves_.start(me, act::stand);
    }
    moves_.animate(me);
}

void Blows::start_hold_out_in_air(Fighter& me) {
    constexpr int variant = 32;
    FighterMoves::take_place_of_picture(me);
    me.state = act::hold_out_in_air;
    moves_.show(me, variant);
    me.begin_animation_anew();
    me.remembered = 0;
    me.moves_when_still = true;
    if (me.change_y != 0) return;
    me.speeds = &moves_.sheet(me).speeds[FighterSheet::jump_high];
    me.change_y = me.speeds->change_y;
}

void Blows::step_hold_out_in_air(Fighter& me) {
    me.sprite.order = behind;
    me.moves_by_itself = true;
    me.moves_when_still = true;
    if (me.wants(order::strike)) me.remembered = me.orders;
    if (me.has(found::is_hit))
        moves_.be_struck_from_air(me);
    else if (me.on_floor())
        moves_.land(me);
    else if (!me.has(found::meets_blow))
        moves_.boxes().add_to(me, moves_.shape(me), box::reach, 0);
    if (moves_.animate(me)) return;
    if (me.remembered != 0) {
        me.orders = std::exchange(me.remembered, 0);
        moves_.start(me, act::strike_in_air);
    } else {
        moves_.start(me, act::fall);
    }
    moves_.animate(me);
}

// The other one flies up: he jumps after him
void Blows::step_appear_behind(Fighter& me) {
    if (me.has(FighterMoves::struck))
        moves_.be_struck(me);
    else if (--me.counter <= 0)
        moves_.start(me, act::crouch_low);
    if (moves_.animate(me)) return;
    FighterMoves::take_place_of_picture(me);
    moves_.show(me, 0);
    moves_.start(me, act::stand);
    moves_.animate(me);
}

}  // namespace game
