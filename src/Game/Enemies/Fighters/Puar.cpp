#include "Game/Enemies/Fighters/Puar.hpp"

#include "Game/Enemies/Wilds/Pterosaur.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int speed_beside_him = 0x120;
constexpr int speed_away = 0x280;
int kept(int speed) { return std::clamp(speed, -speed_beside_him, speed_beside_him); }
}  // namespace

bool Puar::enter() {
    set_up();
    use_looks("puar");
    if (!give_picture(16, {124, static_cast<std::uint8_t>(it().variant != 0 ? 5 : 0)})) return false;
    it().place.x += it().ahead(0xc00);
    it().place.y -= 0x2600;
    it().variant != 0 ? begin_to_go_along() : begin_floating(&Puar::come_in, talks);
    it().own_time = in_16_bits(by_level(256, 212, 196, 180));
    return true;
}

void Puar::begin_floating(void (Puar::*what)(), Step step) {
    start(what, step);
    it().flags.no_hits = it().flags.goes_through = it().flags.stays_when_far = it().flags.never_falls = it().flags.repeats = true;
}

void Puar::come_in() {
    if (around_.is_over()) return begin_to_go_along();
    if (it().timer != 0) return;
    if (around_.level().cue == 0) {
        follow(around_.data().path("puar-intro-2"));
        return;
    }
    if (it().count == 0) {
        it().count = 1;
        it().path_step = it().path_time = 0;
    }
    it().flags.repeats = false;
    if (follow(around_.data().path("puar-intro"))) begin_to_go_along();
}

void Puar::begin_to_go_along() {
    begin_floating(&Puar::go_along, floats);
    it().timer = 64;
}

// He keeps a little behind him
void Puar::stay_near(const PlacedState& who) {
    constexpr int behind = 0x1800;
    const auto look_at = [&](int from) { it().flags.looks_left = from - who.place.x >= 0; };
    const int right_of_him = it().place.x - who.place.x;
    look_at(it().place.x + (who.flags.looks_left ? -behind : behind));
    const int away = it().ahead(right_of_him);
    if (away < 0x1400) {
        it().speed.x = in_16_bits(kept(it().speed.x + it().ahead(10)));
    } else if (away < 0x2400) {
        it().speed.x = in_16_bits(slowed(it().speed.x, 64));
        look_at(it().place.x);
    } else {
        it().speed.x = in_16_bits(kept(it().speed.x - it().ahead(10)));
    }
}

void Puar::keep_height(const PlacedState& who) {
    const int above = who.place.y - it().place.y;
    if (above < 0x600)
        it().speed.y = in_16_bits(std::max(it().speed.y - 10, -speed_beside_him));
    else if (above < 0x1000)
        it().speed.y = in_16_bits(slowed(it().speed.y, 64));
    else
        it().speed.y = in_16_bits(std::min(it().speed.y + 10, speed_beside_him));
}

bool Puar::wants_to_fly_off(const PlacedState& who) {
    if (--it().own_time >= 0) return false;
    const int time = by_level(256, 212, 196, 180);
    const PlacedKind kind = it().variant != 0 ? PlacedKind::yamcha_again : PlacedKind::yamcha;
    const bool is_in_hurry = who.health <= around_.data().health(static_cast<int>(kind), around_.level().difficulty) >> 1;
    it().own_time = in_16_bits(is_in_hurry ? time >> 1 : time);
    return chance(2) != 0;
}

void Puar::go_along() {
    const PlacedState* const who = friend_of_his();
    if (who == nullptr) return;
    stay_near(*who);
    keep_height(*who);
    if (who->health <= 0) return begin_to_end();
    if (it().timer != 0) {
        --it().timer;
    } else {
        constexpr int is_held = 61;  // these are what the player does while others do something with him
        constexpr int gets_up = 73;
        if (const int action = player().action; action >= is_held && action <= gets_up) return begin_to_cheer(*who);
        if (is_hit(*who)) {
            begin_floating(&Puar::be_afraid, is_afraid);
            it().set_speed(0, 0);
            return;
        }
    }
    if (wants_to_fly_off(*who)) begin_to_fly_off();
}

void Puar::begin_to_cheer(const PlacedState& who) {
    begin_floating(&Puar::cheer, cheers);
    it().flags.repeats = false;
    it().set_speed(0, 0);
    if (chance(2) != 0) {
        it().flags.repeats = true;
        it().path_step = 1;
    }
    it().flags.looks_left = it().place.x >= who.place.x;
}

void Puar::cheer() {
    const PlacedState* const who = friend_of_his();
    if (who != nullptr && who->health <= 0) return begin_to_end();
    if (!it().flags.ended) return;
    if (it().path_step == 0) return begin_to_go_along();
    --it().path_step;
    it().flags.repeats = false;
}

void Puar::be_afraid() {
    const PlacedState* const who = friend_of_his();
    if (who == nullptr) return;
    if (who->health <= 0) return begin_to_end();
    if (!is_hit(*who)) return begin_to_go_along();
    if (it().own_time != 0) --it().own_time;
}

void Puar::begin_to_end() {
    begin_floating(&Puar::end, gives_up);
    it().set_speed(0, 0);
}

void Puar::end() {
    ++it().timer;
    if (it().variant == 0) return;
    if (it().timer > 48) it().flags.hidden = (it().timer & 2) != 0;
    if (it().timer > 72) it().flags.gone = true;
}

void Puar::begin_to_fly_off() {
    begin_floating(&Puar::fly_off, floats);
    it().more().own_28 = false;
    it().flags.looks_left = it().sprite.x >= 120;
    it().set_speed(it().ahead(speed_away), 0);
}

// Along the upper end of the screen
void Puar::fly_at_height() {
    if (it().sprite.y < 40)
        it().speed.y = in_16_bits(std::min(it().speed.y + 36, speed_away));
    else if (it().sprite.y > 48)
        it().speed.y = in_16_bits(std::max(it().speed.y - 36, -speed_away));
    else
        it().speed.y = in_16_bits(slowed(it().speed.y, 128));
}

void Puar::fly_off() {
    const PlacedState* const who = friend_of_his();
    fly_at_height();
    if (it().timer != 0) return fly_back(who);
    if (it().sprite.x < -16 || it().sprite.x > 256) {
        it().timer = 1;
        it().flags.looks_left = !it().flags.looks_left;
        it().speed.x = in_16_bits(it().ahead(0x200));
        around_.make(std::make_unique<PterosaurBomb>(around_, it(), Body::Pair{0, 12}));
    }
    if (who != nullptr && who->health <= 0) it().more().own_28 = true;
}

// With something to drop, which falls once he is above the player
void Puar::fly_back(const PlacedState* who) {
    if (it().more().own_28) return begin_to_go_along();
    if (it().count != 0) {
        it().set_speed(0, 0);
        if (++it().count > 16) it().more().own_28 = true;
    } else if (it().flags.looks_left ? it().sprite.x < -16 : it().sprite.x > 256) {
        ++it().count;
    }
    if (who == nullptr) return;
    constexpr int above_him = 0x800;
    const ThingState* const goal = around_.find(who->opponent);
    if (it().count == 0 && goal != nullptr && std::abs(goal->place.x - it().place.x) < above_him) ++it().count;
    if (who->health <= 0) it().more().own_28 = true;
}

}  // namespace game
