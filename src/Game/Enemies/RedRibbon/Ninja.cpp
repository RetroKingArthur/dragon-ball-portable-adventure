#include "Game/Enemies/RedRibbon/Ninja.hpp"

#include "Game/Things/Pictures/Puff.hpp"

#include <algorithm>
#include <string>

namespace game {
namespace {
constexpr int talk_of_group = 43;  // the scene
constexpr int vanishes_away = 200;  // sounds
constexpr int hops_off = 202;
constexpr int comes_to_ground = 203;
}  // namespace

bool Ninja::enter() {
    if (!come({.looks = "ninja", .box = {-16, -20, 16, 19}, .first_hit_step = 17, .tiles = 56, .picture = {128, 0}})) return false;
    if (!is_one_of_group()) {
        begin_to_wait();
        return true;
    }
    it().more().unknown_14 = true;
    it().more().is_boss = false;
    it().health >>= 1;
    begin_intro();
    return true;
}

void Ninja::begin_intro() {
    start(&Ninja::come_in, stands_there);
    it().flags.repeats = it().flags.no_hits = true;
    it().set_speed(0, 0);
    around_.level().flags.is_over = false;
    if (it().variant == 1) around_.begin_scene(talk_of_group);
}

// How far beside the place of the group he stands after the talk
int Ninja::place_in_group() {
    switch (it().variant) {
        case 2: return -40;
        case 3: return -20;
        case 4: return -144;
        case 5: return -192;
        default: return 0;
    }
}

void Ninja::come_in() {
    if (talk_is_over()) {
        show_again();
        it().place.y = place().y * parts_of_pixel;
        if (it().variant == 4 || it().variant == 5) look_at_player();
        it().place.x = (place().x + place_in_group()) * parts_of_pixel;
        return recover();
    }
    if (it().timer == 0) {
        if (cue() == 0) return;
        const int variant = it().variant;
        if (follow(around_.data().path(variant >= 2 && variant <= 5 ? "ninja-intro-" + std::to_string(variant) : "ninja-intro"))) ++it().timer;
    } else if (it().timer == 1) {
        it().flags.repeats = true;
        if (cue() <= 1) return;
        show_again();
        recover();
    }
}

void Ninja::choose() {
    struct Shares {
        int hop_back, hop, above, from_air, hide, knives, stars, returning;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2000   ? Shares{7, 0, 4, 4, 1, 0, 0, 0}
                    : distance < 0x4800 ? Shares{6, 0, 4, 4, 1, 1, 0, 0}
                    : distance < 0x7800 ? Shares{1, 1, 3, 2, 1, 2, 2, 1}
                                        : Shares{0, 7, 3, 2, 0, 1, 2, 1};
    PlacedFlags& more = it().more();
    if (it().owner != ThingName::nobody) {
        if (!more.own_29) shares = {.hop_back = shares.hop_back, .hop = shares.hop};
        more.own_29 = false;
        shares.hide = 0;
    } else if (it().level != 0 && more.own_30) {
        shares.hide = 0;
    }
    switch (pick(number, {shares.hop_back, shares.hop, shares.above, shares.from_air, shares.hide, shares.knives, shares.stars, shares.returning})) {
        case 0: return begin_to_hop_back();
        case 1: return begin_to_hop();
        case 2: return begin_to_vanish(Comes::above);
        case 3: return begin_to_vanish(Comes::throwing);
        case 4: return begin_to_vanish(Comes::hidden);
        case 5: return begin_to_throw(Weapon::knives);
        case 6: return begin_to_throw(Weapon::stars);
        case 7: return begin_to_throw(Weapon::returning);
        default: return;
    }
}

void Ninja::start_still(void (Ninja::*what)(), Step step) {
    start(what, step);
    it().set_speed(0, 0);
}

void Ninja::begin_to_wait() {
    start_still(&Ninja::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().flags.no_hits = false;
    it().timer = in_16_bits(by_level(36, 36, 18, 18));
    if (it().level < 2 ? chance(4) == 0 : chance(2) != 0) choose();
}

void Ninja::wait() {
    if (--it().timer != 0) return;
    look_at_player();
    it().timer = in_16_bits(by_level(36, 36, 18, 18));
    choose();
}

void Ninja::begin_to_hop() {
    start(&Ninja::hop, hops);
    it().flags.falls = true;
    go(chance(128) + 0x1c0);
    it().speed.y = in_16_bits(chance(64) - 0x1c0);
    dust(around_, it(), {8, 12});
    around_.play(hops_off);
}

void Ninja::begin_to_hop_back() {
    start(&Ninja::hop, hops_back);
    it().flags.falls = true;
    it().flags.looks_left = !it().flags.looks_left;  // for the dust
    dust(around_, it(), {8, 12});
    it().flags.looks_left = !it().flags.looks_left;
    go(chance(64) - 0x2a0);
    it().speed.y = -0x1c0;
    around_.play(hops_off);
}

void Ninja::hop() {
    if (it().step == hops || it().step == hops_back) {
        if (!stands()) return;
        it().set_speed(0, 0);
        ++it().step;
    } else if (++it().timer > 2) {
        begin_to_wait();
    }
}

void Ninja::guard() {
    Boss::guard();
    if (!is_strong_one() || chance(2) == 0) return;
    it().flags.guards = false;
    it().more().own_28 = true;
    strike_back();
}

void Ninja::begin_to_vanish(Comes how) {
    comes_ = how;
    start_still(&Ninja::vanish, vanishes);
    it().flags.no_hits = true;
    it().timer = in_16_bits(by_level(16, 8, 4, 4));
    around_.play(vanishes_away);
}

void Ninja::vanish() {
    if (comes_ == Comes::above ? !ended() : ++it().count <= 7) return;
    be_gone();
    if (--it().timer != 0) return;
    switch (comes_) {
        case Comes::above: return begin_from_above();
        case Comes::throwing: return begin_from_air();
        case Comes::hidden: return begin_to_hide();
    }
}

// The other side if this one is outside of where he may go
void Ninja::take_place(int x, int other_side, bool is_outside_there) {
    it().place.x = x;
    if (!is_outside_there) return;
    it().place.x = other_side;
    look_at_player();
}

// Beside the picture, until the player comes there
void Ninja::begin_to_hide() {
    start_still(&Ninja::hide, is_hidden);
    it().flags.no_hits = false;
    const int right = (around_.camera().x + 264) * parts_of_pixel;
    const int left = (around_.camera().x - 24) * parts_of_pixel;
    const int further = around_.tools().random.next() & 0xf00;
    if (it().flags.looks_left)
        take_place(right + further, left, it().limits[2] <= ((right + further) >> 8) + it().right);
    else
        take_place(left - further, right, it().limits[0] >= ((left - further) >> 8) + it().left);
    keep_in_limits();
    around_.make(std::make_unique<HidingPlace>(around_, it()));
    it().timer = in_16_bits(chance(128));
    it().more().own_30 = true;
}

void Ninja::hide() {
    constexpr int waits = 160;
    if (it().sprite.x >= -24 && it().sprite.x <= 264) return;
    if (++it().timer <= waits) return;
    it().timer = 0;
    if (chance(2) != 0) throw_blade(ThrownBlade::Kind::star, {0, 0});
}

void Ninja::begin_to_throw(Weapon weapon) {
    weapon_ = weapon;
    start_still(&Ninja::throw_weapon, gets_ready);
    it().more().stands_firm = true;
    it().flags.repeats = true;
    it().count = 1;
    look_at_player();
    if (weapon == Weapon::stars) it().timer = in_16_bits(it().level != 0 ? chance(4) + 1 : 3);  // so many
    if (weapon != Weapon::returning) return;
    it().timer = in_16_bits(by_level(40, 24, 12, 12));
    it().count = in_16_bits(by_level(3, 1, 1, 1));
}

void Ninja::end_throw() {
    it().more().stands_firm = false;
    begin_to_wait();
}

void Ninja::throw_weapon() {
    constexpr Body::Pair from_hand{24, 0};
    do_not_sink();
    if (it().step == gets_ready) {
        if (++it().path_step > 2) it().step = holds_weapon;
        return;
    }
    if (it().step == holds_weapon) {
        if (!ended() || --it().count != 0) return;
        it().step = throws;
        it().flags.repeats = false;
        return;
    }
    const int age = it().age;
    switch (weapon_) {
        case Weapon::knives:
            if (age == 0xd0 || age == 0xf0 || age == 0x110) throw_blade(ThrownBlade::Kind::knife, from_hand);
            if (ended()) end_throw();
            return;
        case Weapon::stars:
            if (age == 0xd0) throw_blade(ThrownBlade::Kind::star, from_hand);
            if (!ended()) return;
            if (--it().timer == 0) return end_throw();
            it().sprite.begin_again();
            if (it().level != 0) look_at_player();
            return;
        case Weapon::returning:
            if (age == 0xf0) around_.make(std::make_unique<ReturningBlade>(around_, it(), 0));
            if (ended() && --it().timer == 0) end_throw();
    }
}

int Ninja::times_again() { return std::min(around_.tools().random.next() / 0x5555, 2); }

void Ninja::go_above_player() {
    it().set_speed(0, -0x180);
    show_again();
    it().more().stands_firm = true;
    it().place = {opponent().place.x, opponent().place.y - 0x4000};
    keep_in_limits();
    strike(46);
    if (is_one_of_group()) it().extra_power[ThingState::strike_box] >>= 1;
}

void Ninja::begin_from_above() {
    start(&Ninja::attack_from_air, comes_from_above);
    go_above_player();
    changes_attacks_ = is_strong_one();
    if (changes_attacks_) it().path_time = static_cast<std::uint8_t>(times_again());
    around_.play(vanishes_away);
}

void Ninja::go_beside_player() {
    constexpr int beside = 0x4000;
    it().set_speed(0, -0x80);
    show_again();
    it().flags.never_falls = true;
    it().more().stands_firm = true;
    const int player_x = opponent().place.x;
    const int away = (around_.tools().random.next() & 0xf00) + beside;
    if (it().flags.looks_left)
        take_place(player_x + away, player_x - beside, it().limits[2] <= ((player_x + away) >> 8) + it().right);
    else
        take_place(player_x - away, player_x + beside, it().limits[0] >= ((player_x - away) >> 8) + it().left);
    it().place.y = opponent().place.y - beside;
    keep_in_limits();
    it().timer = in_16_bits(by_level(12, 8, 4, 2));
    it().path_step = static_cast<std::uint8_t>(chance(2));  // knives or stars
}

void Ninja::begin_from_air() {
    start(&Ninja::attack_from_air, floats);
    look_at_player();
    go_beside_player();
    it().path_step = static_cast<std::uint8_t>(chance(2));
    changes_attacks_ = false;
    if (is_strong_one()) {
        it().path_time = static_cast<std::uint8_t>(times_again());
        changes_attacks_ = chance(2) != 0;
    }
    around_.play(vanishes_away);
}

void Ninja::attack_again_from_air() {
    if (!ended()) return;
    be_gone();
    if (++it().count < by_level(16, 8, 4, 4)) return;
    if (!changes_attacks_ || chance(2) != 0) {
        it().flags.looks_left = !it().flags.looks_left;
        go_beside_player();
        it().step = floats;
    } else {
        go_above_player();
        it().step = comes_from_above;
    }
}

// Down again, or once more from the beginning
void Ninja::end_in_air() {
    it().more().stands_firm = false;
    it().flags.never_falls = false;
    if (it().path_time == 0) return;
    --it().path_time;
    it().step = vanishes;
    it().flags.no_hits = true;
}

void Ninja::throw_while_floating() {
    const bool knives = it().path_step == 0;
    const int apart = knives ? 4 : 6;
    for (int i = 0; i < 3; ++i)
        if (it().age == 16 * (i + 1)) throw_blade(knives ? ThrownBlade::Kind::knife : ThrownBlade::Kind::star, {-apart * i, apart * i});
    if (!ended()) return;
    it().step = falls_down;
    end_in_air();
}

void Ninja::attack_from_air() {
    switch (it().step) {
        case vanishes: return attack_again_from_air();
        case floats:
            it().speed.y = in_16_bits(std::min(it().speed.y + 8, 128));
            if (ended() && --it().timer == 0) it().step = throws_from_air;
            return;
        case throws_from_air: it().speed.y = in_16_bits(std::min(it().speed.y + 8, 128)); return throw_while_floating();
        case falls_down:
            if (!stands()) return;
            around_.play(comes_to_ground);
            it().speed.y = 0;
            return begin_to_wait();
        case comes_from_above:
            if (!ended()) return;
            it().step = dives;
            it().flags.never_falls = true;
            return;
        case dives:
            it().speed.y = in_16_bits(std::min(it().speed.y + 64, 0x500));
            if (!stands()) return;
            it().step = ends_dive;
            it().speed.y = 0;
            around_.play(comes_to_ground);
            return end_in_air();
        default:
            if (!ended()) return;
            look_at_player();
            begin_to_hop_back();
    }
}

bool NinjaGroup::enter() {
    constexpr int members = 5;
    me() = {};  // it is no thing itself, only its name is needed
    for (engine::SpriteBox& box : me().sprite.boxes) box.kind = 0;
    for (int i = 1; i <= members; ++i) {
        PlacedState* const one = around_.place({.kind = static_cast<int>(PlacedKind::ninja), .list = ThingPlace::no_list, .variant = i, .level = place_.level, .colour = place_.colour, .x = place_.x, .y = place_.y});
        if (one == nullptr) continue;
        one->owner = around_.name_of(me());
        all_.push_back(one);
    }
    return true;
}

bool NinjaGroup::step(const Input&) {
    std::erase_if(all_, [](const PlacedState* one) { return one->flags.gone; });
    if (all_.empty()) return false;
    constexpr int between_attacks = 120;
    if (++time_ > between_attacks) let_some_attack();
    return true;
}

void NinjaGroup::let_some_attack() {
    time_ = 0;
    const int number = std::min(around_.tools().random.next() / 0x3333, 4);
    const auto [first, second] = number == 0 ? std::pair{1, 0} : std::pair{number, number - 1};
    const auto one = [this](int which) -> PlacedState& { return *all_[static_cast<std::size_t>(which) % all_.size()]; };
    if (chance(4) != 0) Ninja::let_attack(one(first));
    if (chance(2) != 0) Ninja::let_attack(one(second));
}

void NinjaGroup::leave() {
    constexpr ThingPlace::Flag groups[]{ThingPlace::first_group, ThingPlace::second_group, ThingPlace::third_group};
    for (int i = 0; i < 3; ++i)
        if ((place_.flags & groups[i]) != 0) around_.count_beaten(i);
}

}  // namespace game
