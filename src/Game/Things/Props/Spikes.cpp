#include "Game/Things/Props/Spikes.hpp"

namespace game {
namespace {
constexpr int strike_number = 91;
constexpr int steps_to_come_out = 10;
}  // namespace

bool Spikes::enter() {
    set_up();
    use_looks("spikes");
    if (!give_picture(36, {157, 0})) return false;
    it().flags.strikes = true;
    if (it().variant == 0)
        begin_timed();
    else if (it().variant == 1)
        start(&Spikes::wait_for_somebody_near, 0);
    else if (it().variant == 2)
        start(&Spikes::wait_for_step, 3);
    it().flags.is_still = it().flags.goes_through = true;
    return true;
}

int Spikes::phase() { return static_cast<int>(around_.level().steps - static_cast<std::uint32_t>(it().count)) & it().timer; }

void Spikes::begin_timed() {
    constexpr int are_out = 41;
    constexpr int go_in = 49;
    start(&Spikes::come_in_turn, 0);
    it().timer = static_cast<std::int16_t>((64 << (place().extra[2] | place().extra[3] << 8)) - 1);
    it().count = static_cast<std::int16_t>(place().extra[0] | place().extra[1] << 8);
    // They may have been at work for a while
    const auto begin_at = [&](int step, int steps_in) {
        it().step = static_cast<std::uint8_t>(step);
        it().sprite.show(*look());
        it().age = static_cast<std::int16_t>(steps_in * 16);
        engine::Sprite picture = it().sprite.read();
        around_.tools().animator.start_at(picture, steps_in, it().sprite.boxes);
        it().sprite.take(picture, true);
    };
    const int now = phase();
    if (now <= are_out) {
        if (now > steps_to_come_out) it().path_step = static_cast<std::uint8_t>(now - steps_to_come_out + 1);
        begin_at(1, std::min(now, steps_to_come_out));
    } else if (now <= go_in) {
        begin_at(2, now - are_out - 1);
    }
}

void Spikes::come_out(int step) {
    it().step = static_cast<std::uint8_t>(step);
    strike(strike_number);
}

void Spikes::stay_out(int next) {
    constexpr int longest = 32;
    if (!it().flags.ended || ++it().path_step <= longest) return;
    it().path_step = 0;
    it().step = static_cast<std::uint8_t>(next);
}

void Spikes::start_count() {
    const int steps = static_cast<std::int16_t>(place().extra[2] | place().extra[3] << 8);
    it().timer = static_cast<std::int16_t>(steps == 0 ? 1 : steps);
}

bool Spikes::counts_down(int step_out) {
    if (it().timer == 0) return false;
    if (--it().timer == 0) come_out(step_out);
    return true;
}

void Spikes::come_in_turn() {
    if (it().step == 0 && phase() == 0)
        come_out(1);
    else if (it().step == 1)
        stay_out(2);
    else if (it().step == 2 && it().flags.ended)
        it().step = 0;
}

void Spikes::wait_for_somebody_near() {
    if (it().step == 0) {
        if (!counts_down(1) && opponent().shows_in((it().place.x >> 8) - 16, (it().place.y >> 8) - 72, 32, 72)) start_count();
    } else if (it().step == 1) {
        stay_out(2);
    } else if (it().step == 2 && it().flags.ended) {
        it().step = 0;
    }
}

void Spikes::wait_for_step() {
    constexpr int waits = 3;
    constexpr int out = 4;
    constexpr int goes_in = 5;
    constexpr int trembles = 6;
    if (it().step == waits || it().step == trembles) {
        if (counts_down(out) || !opponent().body().is_in_front_of(it().body(), -16, -24, 32, 40) || !opponent().contact.ground) return;
        start_count();
        it().step = trembles;
    } else if (it().step == out) {
        stay_out(goes_in);
    } else if (it().step == goes_in && it().flags.ended) {
        it().step = waits;
    }
}

}  // namespace game
