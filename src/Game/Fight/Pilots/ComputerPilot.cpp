#include "Game/Fight/Pilots/ComputerPilot.hpp"

#include "Game/Fight/Pilots/Orders.hpp"

#include <cstdlib>
#include <utility>

namespace game {
namespace {

constexpr int floor_y = 488;
constexpr int stage_width = 512;
constexpr int view_width = 240;
constexpr int one_level = 256;  // of energy or of a charge

}  // namespace

ComputerPilot::ComputerPilot(const FightData& data, engine::Random& random, const FightMoment& moment, Two& two, int side, int style, std::function<bool()> can_do_great_attack)
    : data_(data),
      random_(random),
      moment_(moment),
      two_(two),
      me_(two_[static_cast<std::size_t>(side)]),
      other_(two_[static_cast<std::size_t>(1 - side)]),
      style_(data.computer.styles.at(static_cast<std::size_t>(style))),
      can_do_great_attack_(std::move(can_do_great_attack)),
      move_(data.computer.choices.at(0).moves[0]),
      time_(static_cast<std::int16_t>(move_.steps)) {}

bool ComputerPilot::step(const Input&) {
    if (!plays_row_)
        step_move();
    else if (!moment_.stands_still)
        step_row();
    return true;
}

void ComputerPilot::begin_row(int row) {
    row_ = row;
    next_ = 0;
    time_ = 0;
    me_.remembered = 0;
    plays_row_ = true;
}

void ComputerPilot::step_row() {
    const ComputerKnowledge::Answers& answers = style_.answers;
    if (me_.in_air && (me_.touched & touch::floor) != 0) {
        begin_row(answers.landed);
    } else if ((me_.found & found::breaks_guard) != 0) {
        begin_row(me_.in_air ? answers.broke_guard_in_air : answers.broke_guard);
    } else if (me_.state == act::appear_behind) {
        const auto& rows = data_.computer.great_attack_rows.at(static_cast<std::size_t>(style_.great_attack_rows));
        begin_row(rows.at(static_cast<std::size_t>(me_.character)).at(static_cast<std::size_t>(other_.character)));
    }
    held_ = 0;
    const ComputerKnowledge::Row& row = data_.computer.rows.at(static_cast<std::size_t>(row_));
    const ComputerKnowledge::Order& now = row.at(next_);
    if (time_ < now.after) {
        me_.orders = held_;
        ++time_;
        return;
    }
    if (!now.lets_forward_go) held_ = now.orders & order::forward;
    me_.orders = now.orders | held_;
    time_ = 0;
    if (++next_ >= row.size()) plays_row_ = false;
}

bool ComputerPilot::answer_blow() {
    const ComputerKnowledge::Answers& answers = style_.answers;
    if ((me_.found & (found::has_hit | found::blow_is_over | found::breaks_guard)) != 0)
        begin_row(me_.in_air ? answers.hit_in_air : me_.state == act::storm ? answers.hit_storming : answers.hit);
    else if ((me_.found & found::guard_was_hit) != 0)
        begin_row(me_.in_air ? answers.was_guarded_in_air : answers.was_guarded);
    else
        return false;
    return true;
}

void ComputerPilot::step_move() {
    me_.orders = 0;
    measure();
    if (answer_blow()) return;
    choose_move();
    me_.orders = held_;
    act(move_);
    ++time_;
}

void ComputerPilot::measure() {
    const FighterShape& mine = data_.fighter(me_.character).shape;
    const FighterShape& his = data_.fighter(other_.character).shape;
    const int x = me_.x >> 8;
    const int y = me_.y >> 8;
    const int other_x = other_.x >> 8;
    const int other_y = other_.y >> 8;
    distance_x_ = std::abs(me_.x > other_.x ? other_x + his.right - (x + mine.left) : x + mine.right - (other_x + his.left));
    distance_y_ = std::abs(me_.y > other_.y ? other_y + his.bottom - (y + mine.top) : y + mine.bottom - (other_y + his.top));
    to_edge_ = (x < stage_width / 2 ? x : stage_width - x) + mine.left;
}

int ComputerPilot::strength() const {
    const auto weakness = [this](int health) { return health < style_.very_weak ? 2 : health < style_.weak ? 1 : 0; };
    return weakness(me_.health) * 3 + weakness(other_.health);
}

void ComputerPilot::choose_move() {
    if (me_.state == act::come_to && situation_ != comes_to) return take(comes_to, comes_to);
    if (situation_ == free) {
        if (other_.state == act::come_to) return take(other_comes_to, other_comes_to);
        if (other_.state == act::storm) return take(other_storms, other_storms);
        if (other_.charge > 0) return take(other_charges, other_charges);
        if (other_.state == act::fire_wave) return take(other_fires, other_fires);
        if (other_.state == act::do_great_attack) return take(other_does_great_attack, other_does_great_attack);
    }
    if (time_ <= move_.steps) return;
    const int in_air = (me_.in_air ? 1 : 0) + (other_.in_air ? 1 : 0);
    const int distance = distance_x_ > style_.far ? 2 : distance_x_ > style_.middle ? 1 : 0;
    take(free, in_air * 3 + distance);
}

void ComputerPilot::take(int situation, int row) {
    situation_ = situation;
    int number = style_.choices.at(static_cast<std::size_t>(row)).at(static_cast<std::size_t>(strength()));
    int chance = random_.next_rest(100);
    if (number == 0) number = 1;  // the first one is for the beginning only
    const ComputerKnowledge::Choice& choice = data_.computer.choices.at(static_cast<std::size_t>(number));
    std::size_t which = 0;
    while (which < choice.chances.size() && choice.chances[which] <= chance) chance -= choice.chances[which++];
    move_ = choice.moves[which];
    time_ = 0;
    count_ = 0;
    wait_ = 0;
}

void ComputerPilot::act(const Move& move) {
    switch (move.act) {
        case Act::keep_distance: return keep_distance(move.first, move.second);
        case Act::run_and_strike: return run_and_strike(move.first, move.second);
        case Act::strike_when_near:
            if (distance_x_ < move.first) strike_now_and_then(move.second);
            return;
        case Act::jump_and_strike: return jump_and_strike(move.first, move.second);
        case Act::strike_after_strike: return strike_after_strike();
        case Act::charge_wave: return charge_wave(move.first);
        case Act::rush_now_and_then: return rush_now_and_then(move.first, move.second);
        case Act::guard: return guard(move.first, move.second);
        case Act::answer: return answer(move.first, move.second);
        case Act::great_attack: return great_attack(move.first);
        case Act::climb_walls: return climb_walls(move.first, move.second);
        case Act::hover_and_charge: return hover_and_charge(move.first, move.second);
    }
}

void ComputerPilot::keep_distance(int far, int near) {
    if (me_.in_air) {
        // To the middle of the stage
        const bool to_the_right = me_.x >> 8 < stage_width / 2;
        me_.orders |= to_the_right == me_.looks_right ? order::forward : order::back;
        return;
    }
    if (distance_x_ > far)
        me_.orders |= order::dash_forward;
    else if (distance_x_ > far >> 1)
        me_.orders |= order::forward;
    if (to_edge_ < near) {
        me_.orders |= order::jump | order::forward;
        return;
    }
    if (distance_x_ < near) {
        me_.orders |= order::back;
        return;
    }
    constexpr int ways = 7;  // most of them stand still
    constexpr int forward = 3;
    constexpr int forward_too = 4;
    constexpr int back = 6;
    if (--count_ <= 0) {
        if (distance_x_ < (far + near) >> 2 && random_.next_rest(3) == 0) {
            walk_ = 0;
            count_ = 10;
            me_.orders |= order::dash_back;
        } else {
            walk_ = random_.next_rest(ways);
            count_ = static_cast<std::int16_t>(random_.next_rest(10) + 5);
        }
    }
    if (walk_ == forward || walk_ == forward_too)
        me_.orders |= order::forward;
    else if (walk_ == back)
        me_.orders |= order::back;
}

void ComputerPilot::strike_now_and_then(int pause) {
    if (--wait_ > 0) return;
    me_.orders |= order::strike;
    wait_ = static_cast<std::int8_t>(pause);
}

void ComputerPilot::run_and_strike(int near, int pause) {
    if (me_.state == act::hover) me_.orders |= order::jump;
    if (me_.in_air) return;
    me_.orders |= order::dash_forward;
    if (distance_x_ < near) strike_now_and_then(pause);
}

void ComputerPilot::jump_and_strike(int steps, int pause) {
    constexpr int near = 30;
    constexpr int same_height = 20;
    if (!me_.in_air && time_ > steps) {
        me_.orders |= order::jump | order::forward;
        return;
    }
    if (distance_x_ > near) me_.orders |= order::forward;
    if (me_.state == act::hover) me_.orders |= order::jump;
    if (distance_y_ < same_height) strike_now_and_then(pause);
}

void ComputerPilot::strike_after_strike() {
    if (!other_.attacks) return;
    if ((me_.found & found::blow_is_over) != 0)
        me_.orders |= order::strike;
    else if ((me_.found & found::is_near) != 0)
        me_.orders |= order::strike | order::strike_up;
}

void ComputerPilot::charge_wave(int level) {
    const int charged = me_.charge / one_level;
    if (me_.energy >> 8 <= charged || level <= charged)
        me_.orders |= order::let_go;
    else
        me_.orders = order::charge | (me_.charge == 0 ? order::begin_charge : 0);
}

void ComputerPilot::rush_now_and_then(int near, int pause) {
    if (me_.state == act::hover) me_.orders |= order::jump;
    if (me_.in_air || --wait_ > 0) return;
    me_.orders |= order::dash_forward | (distance_x_ < near ? order::strike : 0);
    wait_ = static_cast<std::int8_t>(pause);
}

void ComputerPilot::guard(int after, int chance) {
    if (other_.attacks) me_.orders |= order::back;
    if (me_.state != act::guard || me_.speed_x != 0) return;
    if (++count_ > after && random_.next_rest(100) < chance) me_.orders |= order::up | order::back | order::dash_forward | order::dash_back;
}

void ComputerPilot::answer(int after, int chance) {
    if (++count_ <= after || random_.next_rest(100) >= chance) return;
    const bool is_dangerous = other_.state == act::fire_wave || other_.charge > 0 || other_.in_air || other_.state == act::storm;
    me_.orders |= is_dangerous ? order::guard : order::strike;
}

void ComputerPilot::great_attack(int after) {
    me_.orders |= order::great_attack;
    if (++wait_ >= after && can_do_great_attack_()) time_ = static_cast<std::int16_t>(move_.steps);
}

std::uint32_t ComputerPilot::to_near_edge_of_view() const {
    const bool to_the_right = me_.screen_x > view_width / 2;
    return to_the_right == me_.looks_right ? order::forward : order::back;
}

void ComputerPilot::climb_walls(int chance_up, int height) {
    if (me_.in_air) return climb_in_air(chance_up, height);
    me_.orders |= order::jump | to_near_edge_of_view();
}

void ComputerPilot::climb_in_air(int chance_up, int height) {
    switch (me_.state) {
        case act::jump:
            me_.orders |= to_near_edge_of_view() | (me_.speed_y > 0 ? order::jump : 0);
            return;
        case act::cling: me_.orders |= random_.next_rest(100) < chance_up ? order::up : order::forward; return;
        case act::leave_wall_high: me_.orders |= order::forward; return;
        case act::leave_wall:
            if (me_.y >> 8 < floor_y - height) me_.orders |= order::forward;
            return;
        default: return;
    }
}

bool ComputerPilot::is_close() const {
    constexpr int close = 20;
    return distance_x_ < close && distance_y_ < close;
}

void ComputerPilot::hover_and_charge(int level, int height) {
    me_.orders |= order::back;
    if (!me_.in_air) {
        me_.orders |= order::jump;
        return;
    }
    if (me_.state == act::hover) return hover(level);
    if (me_.y >> 8 > floor_y - height) return;
    if (me_.energy >= one_level) {
        me_.orders |= order::jump;
        wait_ = 1;
        return;
    }
    end_move_soon();
    if (is_close()) me_.orders |= order::strike;
}

void ComputerPilot::hover(int level) {
    constexpr int is_ready = 1;
    constexpr int charges = 2;
    if (is_close()) {
        me_.orders |= order::strike;
    } else if (me_.energy < one_level) {
        end_move_soon();
        me_.orders |= order::jump;
    } else if (wait_ == is_ready) {
        me_.orders |= order::charge | order::begin_charge;
        wait_ = charges;
    }
    if (wait_ != charges) return;
    const int charged = me_.charge / one_level;
    if (me_.energy >> 8 <= charged || level <= charged) {
        me_.orders |= order::let_go;
        wait_ = is_ready;
    } else {
        me_.orders |= order::charge;
    }
}

}  // namespace game
