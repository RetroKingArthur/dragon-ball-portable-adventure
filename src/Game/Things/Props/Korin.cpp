#include "Game/Things/Props/Korin.hpp"

#include <cstdlib>

namespace game {
namespace {

constexpr int ground = 224;  // the height of the floor on his tower, in pixels
constexpr int far_away = 0x7fff;
constexpr int not_far = 0x3fff;
constexpr int near = 0x1fff;

int number_between(const KorinHabits::Range& range, int level, engine::Random& random) {
    const auto row = static_cast<std::size_t>(level);
    return range.from.at(row) + random.next_below(range.more.at(row));
}

void show_part(const Surroundings& around, int part, int whole) {
    const int seen = part * 16 / whole;
    around.tools().display.set_mix({seen, 16 - seen});
}

}  // namespace

int Korin::number(const KorinHabits::Range& range) { return number_between(range, it().level, around_.tools().random); }

Korin::Does Korin::choose(const char* situation) {
    int left = chance(16);
    for (const KorinHabits::Choice& choice : habits().choices.at(situation))
        if ((left -= number(choice.of_16)) < 0) return choice.does;
    return Does::nothing;
}

int Korin::distance() {
    constexpr int in_front = 12 * parts_of_pixel;
    return std::abs(opponent().place.x + opponent().ahead(in_front) - it().place.x);
}

bool Korin::enter() {
    set_up();
    use_looks("korin");
    it().flags.strikes = true;
    look_away_from_player();
    it().set_box({-8, -32, 8, -4});
    if (!give_picture(tiles, {186, 0})) return false;
    set(waits_for_start);
    start(&Korin::wait_for_begin, sits);
    it().flags.repeats = true;
    return true;
}

void Korin::hit_by(ThingState& other) {
    constexpr int beside = 20 * parts_of_pixel;
    it().set_speed(other.ahead(128), 0);
    it().place = {other.place.x + other.ahead(beside), other.place.y};
    set(is_caught);
    set(was_caught_now);
    around_.play(801);
    start(&Korin::be_hurt, is_hurt);
    it().flags.no_hits = it().flags.repeats = it().flags.never_falls = true;
    it().flags.falls = false;
}

void Korin::be_hurt() {
    ++it().timer;
    set(was_caught_now, false);
    if (it().timer > 19) {
        it().set_speed(0, 0);
        it().set_acceleration(0, 0);
    }
    if (it().timer <= 29) return;
    it().flags.never_falls = false;
    set(is_caught, false);
    set(vanishes_soon);
    begin_to_hop();
}

void Korin::do_it(Does what) {
    switch (what) {
        case Does::nothing: return;
        case Does::wait: return begin_to_wait();
        case Does::hop: return begin_to_hop();
        case Does::run_away:
        case Does::run_past: return begin_to_run(what);
        case Does::fly: return begin_to_fly();
        case Does::fall: return begin_to_fall();
        case Does::turn: it().speed.x = static_cast<std::int16_t>(-it().speed.x); return;
        case Does::vanish: return begin_to_vanish(Vanishing::on_ground);
        case Does::vanish_in_air: return begin_to_vanish(Vanishing::in_air);
    }
}

void Korin::wait_for_begin() {
    if (!has(waits_for_start)) begin_to_wait();
}

void Korin::begin_to_wait() {
    if (has(has_to_stop)) return begin_to_end();
    start(&Korin::wait, sits);
    it().set_speed(0, 0);
    if (!has(has_just_come)) set(may_vanish);
    it().timer = static_cast<std::int16_t>(has(has_just_come) ? number(habits().rest) : number(habits().waits));
    it().flags.repeats = true;
}

void Korin::wait() {
    if (--it().timer <= 0) {
        if (has(has_just_come)) {
            set(has_just_come, false);
            set(may_vanish);
            it().timer = static_cast<std::int16_t>(number(habits().waits));
        } else {
            const int far = distance();
            const Does next = choose(far <= not_far ? "waited" : far <= far_away ? "waited-far" : "waited-very-far");
            if (next != Does::nothing) return do_it(next);
        }
    }
    choose_what_follows();
    if (has(has_to_stop)) begin_to_end();
}

void Korin::choose_what_follows() {
    const int far = distance();
    const Does next = choose(far <= near ? "waits" : far <= not_far ? "waits-not-far" : far <= far_away ? "waits-far" : "waits-very-far");
    if (far <= near) set(may_vanish, false);
    if (far > not_far) look_away_from_player();
    if (next == Does::nothing) return;
    set(has_just_come, false);
    do_it(next);
}

void Korin::begin_to_end() {
    start(&Korin::end, sits);
    it().set_speed(0, 0);
    it().flags.repeats = true;
}

void Korin::end() {
    const bool has_shadows = it().own_time != 0;
    if (!has_shadows) set(has_stopped);
}

void Korin::begin_to_hop() {
    start(&Korin::hop, jumps);
    it().speed.x = static_cast<std::int16_t>(number(habits().hop.speed));
    it().speed.y = static_cast<std::int16_t>(-number(habits().hop.lift));
    it().flags.falls = it().flags.repeats = true;
    around_.play(200);
}

void Korin::hop() {
    const bool rises = it().speed.y < 0 && !it().contact.ceiling;
    if (rises) {
        if (touches_wall()) do_it(choose("hops-at-wall"));
    } else if (has(vanishes_soon)) {
        set(vanishes_soon, false);
        begin_to_vanish(Vanishing::in_air);
    } else if (!has(may_vanish)) {
        if (!opponent().flags.falls) set(may_vanish);
        begin_to_fall();
    } else {
        do_it(choose("hopped"));
    }
}

void Korin::begin_to_fall() {
    start(&Korin::fall, jumps);
    if (has(has_just_come)) {
        set(may_vanish, false);
        it().timer = static_cast<std::int16_t>(number(habits().rest));
    }
    it().flags.repeats = true;
}

void Korin::fall() {
    const Does next = choose(distance() <= near ? "falls" : "falls-far");
    const auto has_come = [&] {
        set(may_vanish);
        set(has_just_come, false);
    };
    if (has(has_just_come) && --it().timer <= 0) has_come();
    if (has(may_vanish) && next != Does::nothing) return do_it(next);
    if (it().contact.ground) {
        has_come();
        around_.play(203);
        begin_to_wait();
    } else if (touches_wall()) {
        do_it(choose("falls-at-wall"));
    }
}

void Korin::begin_to_run(Does how) {
    run_ = how;
    const bool is_high = how == Does::run_away && chance(16) < number(habits().runs_high);
    const KorinHabits::Leap& leap = is_high ? habits().high_run : habits().run;
    const bool player_is_left = opponent().place.x < it().place.x;
    look_away_from_player();
    start(&Korin::run, player_is_left ? runs_back : runs_on);
    if (!player_is_left) it().flags.looks_left = !it().flags.looks_left;
    const auto row = static_cast<std::size_t>(it().level);
    const int speed = leap.speed.from.at(row) + chance(leap.speed.more.at(row));
    const bool to_the_right = player_is_left == (how == Does::run_away);
    it().speed.x = static_cast<std::int16_t>(to_the_right ? speed : -speed);
    it().speed.y = static_cast<std::int16_t>(-number(leap.lift));
    it().flags.repeats = it().flags.falls = true;
    set(may_vanish, false);
    around_.play(202);
}

void Korin::run() {
    const bool past = run_ == Does::run_past;
    if (touches_wall())
        if (const Does next = choose(past ? "runs-past-at-wall" : "runs-at-wall"); next != Does::nothing) return do_it(next);
    if (!it().contact.ground) return;
    const int far = distance();
    const Does next = past ? choose(far <= near ? "ran-past" : far <= not_far ? "ran-past-not-far" : "ran-past-far") : choose(far <= near ? "ran" : "ran-far");
    it().set_speed(0, 0);
    do_it(next);
}

void Korin::begin_to_fly() {
    start(&Korin::fly, first_flight + around_.tools().random.next_rest(looks));
    it().flags.never_falls = it().flags.repeats = true;
    it().flags.no_hits = it().flags.falls = false;
    around_.tools().display.set_mix({16, 0});
}

void Korin::fly() {
    if (++it().timer >= number(habits().flight)) {
        it().sprite.flags.see_through = false;
        begin_to_vanish(Vanishing::after_flight);
    } else if (it().contact.ceiling) {
        it().flags.never_falls = false;
        begin_to_fall();
    } else if (it().contact.ground || touches_wall()) {
        it().flags.never_falls = false;
        begin_to_hop();
    }
}

void Korin::float_still() {
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
    it().flags.never_falls = true;
    it().flags.falls = false;
}

void Korin::begin_see_through() {
    it().flags.repeats = true;
    set(is_see_through);
    it().sprite.flags.see_through = true;
}

void Korin::end_see_through() {
    it().flags.hidden = it().flags.never_falls = false;
    it().sprite.flags.see_through = false;
    set(is_see_through, false);
}

void Korin::begin_to_vanish(Vanishing how) {
    vanishing_ = how;
    start(&Korin::vanish, how == Vanishing::on_ground ? sits : jumps);
    if (how != Vanishing::on_ground) float_still();
    it().flags.no_hits = true;
    begin_see_through();
    around_.play(201);
}

void Korin::vanish() {
    const int steps = vanishing_ == Vanishing::after_flight ? 15 : 30;
    ++it().timer;
    show_part(around_, steps - it().timer, steps);
    it().shake_x = static_cast<std::int8_t>(habits().trembling.at(static_cast<std::size_t>(it().timer)));
    if (it().timer < steps) return;
    end_see_through();
    if (vanishing_ == Vanishing::after_flight)
        begin_to_stay_away();
    else
        choose_place();
}

// Either he flies himself, together with shadows, or he stays away while some of them stand there
void Korin::choose_place() {
    constexpr int flies = 6;
    if (chance(16) < flies) return send_shadows_flying();
    bool above_ground = around_.tools().random.next_below(2) == 0;
    begin_to_stay_away();
    for (int i = 0; i < number(habits().standing_shadows); ++i) {
        around_.make(std::make_unique<KorinShadow>(around_, it(), above_ground));
        above_ground = !above_ground;
    }
}

void Korin::send_shadows_flying() {
    const KorinHabits::Flight& own = habits().own_flight;
    const KorinHabits::Flight& others = habits().shadow_flight;
    const Body::Pair camera = around_.camera();
    it().place.x = (camera.x + number(own.x)) * parts_of_pixel;
    it().place.y = (ground - number(own.y)) * parts_of_pixel;
    it().speed.x = static_cast<std::int16_t>(number(own.leap.speed));
    it().speed.y = static_cast<std::int16_t>(-number(own.leap.lift));
    begin_to_fly();
    for (int i = 1; i < number(habits().flying); ++i) {
        KorinShadow::Flight flight;
        flight.place.x = (camera.x + number(others.x)) * parts_of_pixel;
        flight.place.y = (camera.y + number(others.y)) * parts_of_pixel;
        flight.speed.x = number(others.leap.speed);
        flight.speed.y = -number(others.leap.lift);
        flight.look = first_flight + around_.tools().random.next_rest(looks);
        around_.make(std::make_unique<KorinShadow>(around_, it(), flight));
    }
}

void Korin::begin_to_stay_away() {
    start(&Korin::stay_away, runs_back);
    it().flags.never_falls = it().flags.repeats = it().flags.hidden = true;
    it().flags.falls = false;
}

void Korin::stay_away() {
    if (++it().timer <= 14) return;
    appears_in_air_ = chance(16) < 8;
    it().place.x = column_beside_player() * parts_of_pixel;
    it().place.y = (appears_in_air_ ? 176 - around_.tools().random.next_below(32) : ground) * parts_of_pixel;
    it().flags.hidden = it().flags.never_falls = false;
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
    begin_to_appear();
}

int Korin::column_beside_player() {
    constexpr int border = 16;
    constexpr int inside = 208;
    const int middle = (opponent().place.x + opponent().ahead(12 * parts_of_pixel)) >> 8;
    engine::Random& random = around_.tools().random;
    random.next();
    const int bits = random.next_below(32);
    const int beside = (bits % 2 != 0 ? -1 : 1) * (bits + 56);
    const int left = around_.camera().x + border;
    const bool is_seen = middle + beside >= left && middle + beside <= left + inside;
    return is_seen ? middle + beside : middle - beside;
}

void Korin::begin_to_appear() {
    start(&Korin::appear, appears_in_air_ ? jumps : sits);
    if (appears_in_air_) {
        it().flags.never_falls = true;
        it().flags.falls = false;
        set(may_vanish);
    }
    set(has_just_come);
    begin_see_through();
}

void Korin::appear() {
    constexpr int steps = 15;
    ++it().timer;
    show_part(around_, it().timer, steps);
    it().shake_x = static_cast<std::int8_t>(habits().trembling.at(static_cast<std::size_t>(it().timer)));
    if (it().timer < steps) return;
    end_see_through();
    it().flags.no_hits = false;
    if (appears_in_air_)
        begin_to_fall();
    else
        begin_to_wait();
}

bool KorinShadow::enter() {
    PlacedState& korin = static_cast<PlacedState&>(*maker());
    begin_as_look();
    int look = above_ground_ ? 2 : 0;
    me().flags.repeats = true;
    if (flight_) {
        look = flight_->look;
        me().place = flight_->place;
        me().set_speed(flight_->speed.x, flight_->speed.y);
        me().flags.never_falls = true;
    } else {
        me().place.x = (around_.camera().x + around_.tools().random.next_below(256)) * parts_of_pixel;
        const int height = above_ground_ ? number_between(around_.data().korin().shadow_height, korin.level, around_.tools().random) : 0;
        me().place.y = (ground - height) * parts_of_pixel;
    }
    give_picture(Korin::tiles, around_.data().looks("korin").at(static_cast<std::size_t>(look)));
    me().sprite.flags.see_through = true;
    me().sprite.set_order(16);
    ++korin.own_time;
    return true;
}

void KorinShadow::leave() {
    if (ThingState* const korin = owner(); korin != nullptr) --static_cast<PlacedState*>(korin)->own_time;
    Helper::leave();
}

void KorinShadow::fade(int steps) {
    show_part(around_, steps - me().timer, steps);
}

void KorinShadow::behave() {
    constexpr int stands = 74;
    const ThingState* const korin = owner();
    ++me().timer;
    const bool goes_on = korin != nullptr && (korin->more_flags & (Korin::is_caught | (fades_ || flight_ ? std::uint32_t{Korin::is_see_through} : 0u))) == 0;
    if (!goes_on) {
        me().flags.gone = true;
    } else if (flight_) {
        const int steps = around_.data().korin().flight.at(static_cast<const PlacedState*>(korin)->level);
        fade(steps);
        if (me().timer < steps) return;
        me().timer = 0;
        me().flags.gone = true;
    } else {
        // Time passes twice as fast for those that stand there
        if (fades_) fade(stands + 1);
        if (++me().timer <= stands) return;
        me().timer = 0;
        if (fades_) me().flags.gone = true;
        fades_ = true;
    }
}

}  // namespace game
