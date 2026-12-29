#include "Game/Enemies/Demons/BigDemon.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr const char* furious = "big-demon";  // these colours
constexpr int thunders = 310;                 // sounds
constexpr int strikes_down = 608;
}  // namespace

bool BigDemon::enter() {
    if (!come({.looks = "big-demon", .box = {-12, -10, 12, 24}, .first_hit_step = 10, .tiles = 70, .picture = {149, 0}})) return false;
    start(&BigDemon::come_in, stands_there);
    it().flags.repeats = true;
    it().flags.looks_left = false;
    it().set_speed(0, 0);
    return true;
}

void BigDemon::come_in() {
    if (talk_is_over()) {
        it().place = {0x1cf00, 0x21f98};
        look_at_player();
        return recover();
    }
    if (it().timer == 2) {
        if (cue() > 3) recover();
        return;
    }
    if (cue() <= it().timer || !follow(around_.data().path(it().timer == 0 ? "big-demon-intro" : "big-demon-intro-2"))) return;
    begin_next_path();
    if (it().timer == 2) it().flags.repeats = true;
}

void BigDemon::guard() {
    if (forgets_hits()) forget_hits();
    it().more().own_28 = true;
    choose_attack();
}

void BigDemon::choose() {
    struct Shares {
        int attack, wait, back, far_back, before, far_before, away;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x3000   ? Shares{4, 3, 0, 0, 5, 2, 1}
                    : distance < 0x5000 ? Shares{6, 6, 1, 0, 2, 1, 0}
                    : distance < 0x7800 ? Shares{4, 4, 3, 3, 1, 1, 0}
                                        : Shares{2, 0, 4, 8, 0, 0, 2};
    if (distance < 0x3000 && it().contact.wall_behind) {
        shares.away = 6;
        shares.before = 0;
    }
    if (it().own_time > 2) {  // so often in a row
        shares.wait = 16;
        it().own_time = 0;
    }
    switch (pick(number, {shares.attack, shares.wait, shares.back, shares.far_back, shares.before, shares.far_before, shares.away})) {
        case 0: return choose_attack();
        case 1: return begin_to_wait();
        case 2: return begin_to_vanish(-1, Then::goes_on);
        case 3: return begin_to_vanish(-3, Then::goes_on);
        case 4: return begin_to_vanish(1, Then::goes_on);
        case 5: return begin_to_vanish(3, Then::goes_on);
        case 6: return begin_to_vanish(5, Then::goes_on_too);
        default: return;
    }
}

void BigDemon::choose_attack() {
    struct Shares {
        int strike, behind, before, far;  // the last one counts for lightning, and again for the storm
        int beside;                       // the same
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x3000 ? Shares{0, 5, 5, 0, 4} : distance < 0x6000 ? Shares{6, 2, 3, 0, 4} : Shares{0, 4, 1, 7, 0};
    if (shares.beside != 0 && is_weakened()) shares.beside = 3;
    if (distance >= 0x3000 && distance < 0x6000 && it().contact.wall_behind) {
        shares.before = 11;
        shares.strike = shares.behind = 0;
    }
    switch (pick(number, {shares.strike, shares.behind, shares.before, shares.far, shares.beside, shares.far, shares.beside})) {
        case 0: return begin_to_strike();
        case 1: return begin_to_vanish(-1, Then::strikes);
        case 2: return begin_to_vanish(1, Then::strikes);
        case 3: return begin_to_send();
        case 4: return vanish_behind_or_before(Then::sends);
        case 5: return begin_storm();
        case 6: return vanish_behind_or_before(Then::storms);
        default: return;
    }
}

void BigDemon::begin_to_wait() {
    stand_ready();
    start(&BigDemon::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(32, 28, 20, 16));
}

void BigDemon::wait() {
    do_not_sink();
    it().timer = in_16_bits(it().timer - (sees_opponent(-60, -40, 98, 88) ? 4 : 1));
    if (it().timer >= 0) return;
    it().timer = in_16_bits(by_level(32, 28, 20, 16));
    choose();
}

// `far`: to the player, in 32 pixels
void BigDemon::begin_to_vanish(int far, Then then) {
    ++it().own_time;
    stand_ready();
    start(&BigDemon::vanish_and_return, vanishes);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = in_16_bits(it().ahead(far * -32));
    it().count = chance(2) != 0 ? 8 : 20;
    it().path_step = static_cast<std::uint8_t>(then);
    if (is_furious()) it().more().stands_firm = true;
    around_.play(405);
}

// On the side where there is room
void BigDemon::vanish_behind_or_before(Then then) {
    constexpr int far = 6;
    constexpr int near_limit = 4;
    const bool is_right_of_him = opponent().place.x <= it().place.x;
    const int x = (opponent().place.x + (is_right_of_him ? -far : far) * 32 * parts_of_pixel) >> 8;
    const bool has_room = it().limits[0] + near_limit <= x + it().left && it().limits[2] - near_limit >= x + it().right;
    begin_to_vanish(has_room ? -far : far, then);
}

void BigDemon::vanish_and_return() {
    do_not_sink();
    if (it().step == vanishes) {
        if (!ended()) return;
        it().flags.hidden = it().flags.no_hits = true;
        if (!stands() || --it().count >= 0) return;
        const bool from_himself = static_cast<Then>(it().path_step) == Then::goes_on;
        it().place.x = (from_himself ? it().place.x : opponent().place.x) + it().timer * parts_of_pixel;
        keep_in_limits();
        it().step = comes_back;
        return;
    }
    it().flags.no_hits = it().flags.hidden = false;
    if (ended()) go_on_with(static_cast<Then>(it().path_step));
}

void BigDemon::go_on_with(Then then) {
    switch (then) {
        case Then::attacks: return choose_attack();
        case Then::strikes: return begin_to_strike();
        case Then::sends: return begin_to_send();
        case Then::storms: return begin_storm();
        default:
            it().more().stands_firm = false;
            choose();
    }
}

void BigDemon::begin_attack(void (BigDemon::*what)(), Step step) {
    stand_ready();
    start(what, step);
    look_at_player();
    it().set_speed(0, 0);
    it().more().stands_firm = true;
    if (is_furious()) show_fury(furious);
}

void BigDemon::end_attack() {
    it().more().stands_firm = false;
    if (is_furious()) end_fury();
}

void BigDemon::rest() {
    if (ended() && --it().count < 0) choose();
}

void BigDemon::begin_to_strike() {
    begin_attack(&BigDemon::draw_back_and_strike, draws_back);
    it().timer = in_16_bits(by_level(14, 4, 4, 4));
    it().count = in_16_bits(by_level(16, 10, 8, 8));
    strike(121);
}

void BigDemon::draw_back_and_strike() {
    do_not_sink();
    if (it().step == has_struck) return rest();
    if (!ended()) return;
    if (it().step == strikes) {
        it().step = has_struck;
        end_attack();
    } else if (--it().timer < 0) {
        it().step = strikes;
        around_.play(300);
    }
}

void BigDemon::begin_to_send() {
    begin_attack(&BigDemon::send, gets_ready);
    it().timer = in_16_bits(by_level(24, 20, 18, 16));
    it().count = in_16_bits(by_level(12, 10, 8, 8));
    it().path_step = is_weakened() ? 3 : 2;  // how many more
    if (it().level != 0 && chance(2) != 0) ++it().path_step;
}

void BigDemon::begin_to_gather() {
    it().step = gathers;
    it().timer = in_16_bits(by_level(16, 15, 14, 13));
    it().flags.repeats = true;
}

void BigDemon::send() {
    do_not_sink();
    switch (it().step) {
        case gets_ready:
            if (ended() && --it().timer < 0) begin_to_gather();
            return;
        case gathers:
            if (it().timer % 8 == 0) around_.play(thunders);
            if (--it().timer >= 0) return;
            it().step = sends;
            it().flags.repeats = false;
            return;
        case sends:
            if (it().age == 0x30) send_one();
            if (!ended()) return;
            if (it().path_step != 0) {
                --it().path_step;
                return begin_to_gather();
            }
            it().step = has_sent;
            return end_attack();
        default: return rest();
    }
}

void BigDemon::send_one() {
    const int speed = chance(256) | 0x300;
    const int angle = (it().path_step % 2 == 0 ? chance(16) - 34 : chance(32) + 4) & (engine::full_turn - 1);
    const int across = engine::sine_wave()[static_cast<std::size_t>(angle + engine::full_turn / 4)];
    const int down = engine::sine_wave()[static_cast<std::size_t>(angle)];
    around_.make(std::make_unique<Lightning>(
        around_, it(), Lightning::Plan{.from = {36, 4}, .speed = {speed * across >> 14, speed * down >> 14}, .acceleration = {across >> 10, down >> 10}, .strike = 122}));
}

void BigDemon::begin_storm() {
    begin_attack(&BigDemon::storm, gets_ready);
    it().timer = in_16_bits(by_level(28, 24, 22, 20));
    it().count = in_16_bits(by_level(12, 10, 8, 8));
    it().path_step = it().level > 1 ? 42 : 30;
}

void BigDemon::storm() {
    constexpr int turns_away_after = 12;  // steps, if the player is behind him
    constexpr int behind = 0xf00;
    do_not_sink();
    switch (it().step) {
        case gets_ready:
            look_at_player();
            if (!ended() || --it().timer >= 0) return;
            it().step = gathers;
            it().timer = in_16_bits(by_level(96, 88, 84, 80));
            it().flags.repeats = true;
            return;
        case gathers: {
            if (it().timer % 8 == 0) {
                around_.play(thunders);
                around_.shake(2);
            }
            const int x = opponent().place.x;
            const bool is_behind = it().flags.looks_left ? it().place.x - behind < x : it().place.x + behind > x;
            if (it().level != 0 && is_behind && ++it().path_time > turns_away_after) {
                end_attack();
                it().step = has_sent;
                return;
            }
            if (--it().timer >= 0) return;
            it().step = sends;
            around_.shake(4);
            return around_.flash();
        }
        case sends:
            if (it().age == 0x30) {
                around_.make(std::make_unique<Lightning>(around_, it(), Lightning::Plan{.from = {36, 4}, .speed = {0x640, 0}, .acceleration = {}, .strike = 123}));
                around_.shake(2);
            }
            if (--it().path_step != 0) return;
            it().step = has_sent;
            return end_attack();
        default:
            it().flags.repeats = false;
            return rest();
    }
}

namespace {
constexpr engine::AnimationName bright{130, 23};
constexpr int pale = 22;
}  // namespace

bool Lightning::enter() {
    begin_as_shot();
    me().flags.shares_tiles = true;
    const bool has_room = give_picture(128, {149, 20});
    me().sprite.show(bright);
    if (!has_room) return false;
    put_before(plan_.from);
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().set_acceleration(me().ahead(plan_.acceleration.x), plan_.acceleration.y);
    me().flags.goes_through = me().flags.never_falls = me().flags.repeats = true;
    strike(plan_.strike);
    around_.make(std::make_unique<LightningGlow>(around_, &me()));
    around_.play(strikes_down);
    return true;
}

void Lightning::behave() {
    if (owner() == nullptr || me().contact.ground) {
        me().flags.gone = true;
        return;
    }
    if (me().flags.ended) me().sprite.variant = me().sprite.variant == bright.variant ? pale : bright.variant;
}

bool LightningGlow::enter() {
    begin_as_shot();
    const bool has_room = give_picture(16, {149, 20});
    me().sprite.show({150, 1});
    if (!has_room) return false;
    me().flags.no_hits = me().flags.goes_through = me().flags.is_still = me().flags.never_falls = me().flags.repeats = true;
    return true;
}

void LightningGlow::behave() {
    const ThingState* const lightning = owner();
    if (lightning == nullptr || lightning->contact.ground) {
        me().flags.gone = true;
        return;
    }
    if (++me().timer % 2 != 0) {
        me().before.x = (15 - chance(32)) * parts_of_pixel;
        me().before.y = (15 - chance(32)) * parts_of_pixel;
    }
    me().place = {lightning->place.x + me().before.x, lightning->place.y + me().before.y};
}

bool SteeredLightning::enter() {
    begin_as_shot();
    take_next_place({0x8c0, 0x200, 6}, {150, 0});
    put_before(plan_.from);
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().flags.goes_through = me().flags.never_falls = me().flags.repeats = true;
    strike(plan_.strike, ThingState::strike_box, Power::own);
    me().extra_power[ThingState::strike_box] >>= 3;
    me().push_x[ThingState::strike_box] = 0;
    around_.play(strikes_down);
    me().charge = static_cast<std::int8_t>(plan_.charge);
    switch (plan_.charge) {
        case 0:
            me().count = 3;  // so often it can still strike
            me().set_speed(0, 0);
            break;
        case 1:
            me().count = 5;
            me().speed.x >>= 1;
            break;
        case 2: me().count = 2; break;
        case 3: me().count = 8; break;
        default: break;
    }
    return true;
}

void SteeredLightning::steer() {
    constexpr int most = 16;
    constexpr std::uint16_t up = 0x40;
    constexpr std::uint16_t down = 0x80;
    const std::uint16_t held = around_.player().held;
    std::int16_t& turn = me().acceleration.y;
    if ((held & up) != 0)
        turn = in_16_bits(std::max(turn - 2, -most));
    else if ((held & down) != 0)
        turn = in_16_bits(std::min(turn + 2, most));
    else
        turn = in_16_bits(slowed(turn, 2));
}

void SteeredLightning::behave() {
    if (owner() == nullptr || me().contact.ground) {
        me().flags.gone = true;
        return;
    }
    const bool is_weak = me().charge <= 1;
    if (me().charge != 0) steer();
    if (me().flags.has_struck) {
        if (me().count == 0) {
            me().flags.gone = me().flags.no_hits = true;
            return;
        }
        if (me().timer == 0 && me().charge <= 2) {
            me().speed.x >>= 1;
            me().speed.y = 0;
        }
        if (++me().timer > 3) {
            me().timer = 0;
            --me().count;
            me().flags.has_struck = false;
        }
    }
    if (!me().flags.ended) return;
    if (me().sprite.variant == 0) {
        if (is_weak) me().speed.x >>= 1;
        me().sprite.variant = 1;
    } else if (is_weak) {
        me().flags.gone = true;
    } else {
        me().sprite.variant = 0;
    }
}

}  // namespace game
