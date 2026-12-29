#include "Game/Things/Props/FoundThing.hpp"

#include "Game/SmallGames/RockCrushing.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Props/FoundWindow.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int fastest = 0x680;

int fallen(int speed) { return std::min(speed + 64, fastest); }
std::int16_t number(int value) { return static_cast<std::int16_t>(value); }

}  // namespace

void FoundThing::hit_by(ThingState& other) {
    // Something of the player's that is just where he is counts as himself
    ThingState* const owner = around_.find(other.owner);
    const bool is_with_owner = owner != nullptr && owner->kind == ThingState::Kind::player && other.place.x == owner->place.x && other.place.y == owner->place.y;
    ThingState& who = is_with_owner ? *owner : other;
    if (who.kind == ThingState::Kind::player) taken_by(static_cast<PlayerState&>(who));
}

void FoundThing::wait_for_player() {
    it().nothing_from[ThingState::body_box] = 0x1fdd8;
    it().does[ThingState::body_box] = 0;
}

void FoundThing::fall_out(int speed) {
    it().speed.y = number(speed);
    it().flags.never_falls = false;
    it().contact = {};
    it().path_step = 1;
    it().flags.no_hits = true;
}

void FoundThing::fall() {
    if (!it().flags.never_falls) it().speed.y = number(fallen(it().speed.y));
}

void FoundThing::hover() {
    it().speed.y = number(around_.data().hovering(it().own_time >> 3 & 3));
    ++it().own_time;
}

void FoundThing::grow_old() {
    constexpr int can_be_taken = 32;
    constexpr int blinks = 192;
    constexpr int disappears = 255;
    std::uint8_t& age = it().path_step;
    if (age == 0) return;
    ++age;
    if (age == can_be_taken) it().flags.no_hits = false;
    if (age > blinks) it().flags.hidden = (age & 2) != 0;
    if (age == disappears) it().flags.gone = true;
}

void FoundThing::stay_away() {
    it().health = 1;
    it().vanish();
    it().flags.no_hits = true;
}

void FoundThing::disappear() { it().flags.goes_next = it().flags.no_hits = it().flags.hidden = true; }

void FoundThing::give_points(PlayerState& who, bool in_front) {
    if (worth() == 0) return;
    who.points += worth();
    around_.show_won(me(), {}, number(worth()), in_front);
}

bool Item::enter() {
    set_up();
    const char* const looks = [&] {
        switch (static_cast<PlacedKind>(place().kind)) {
            case PlacedKind::energy_2: return "item-energy-2";
            case PlacedKind::energy_3: return "item-energy-3";
            case PlacedKind::energy_4: return "item-energy-4";
            case PlacedKind::invincible: return "item-invincible";
            case PlacedKind::charge: return "item-charge";
            case PlacedKind::life: return "item-life";
            case PlacedKind::time: return "item-time";
            case PlacedKind::points: return "item-points";
            default: return "item-energy-1";
        }
    }();
    use_looks(looks);
    wait_for_player();
    if (!give_picture(9, around_.data().looks(looks).front(), InOrder{5})) return false;
    begin_to_lie();
    return true;
}

void Item::begin_to_lie() {
    start(&Item::lie, 0);
    it().set_speed(0, 0);
    it().flags.goes_through = it().flags.never_falls = it().flags.passes_things = true;
    if (falls_out()) {
        fall_out(is(PlacedKind::points) ? -0x600 : -0x300);
        if (is(PlacedKind::points)) it().speed.x = number(chance(0x400) - 0x200);
    }
    switch (static_cast<PlacedKind>(place().kind)) {
        case PlacedKind::energy_1: it().timer = 0x20; break;
        case PlacedKind::energy_2: it().timer = 0x80; break;
        case PlacedKind::energy_3: it().timer = 0x100; break;
        case PlacedKind::energy_4: it().timer = it().count = 0x400; break;
        case PlacedKind::points: it().flags.repeats = true; break;
        default: break;
    }
    it().step = it().variant;
    it().charge = 0;
}

// Some lives come only after something else was found
bool Item::is_there_already() {
    constexpr std::uint32_t after_44 = 0x100;
    constexpr std::uint32_t after_15 = 0x200;
    const Unlocks::Bits& stored = around_.save().unlocks.stored;
    return ((place().flags & after_44) == 0 || Unlocks::has(stored, 44)) && ((place().flags & after_15) == 0 || Unlocks::has(stored, 15));
}

void Item::jump_back_from_edges() {
    constexpr int edge = 58;
    it().speed.x = number(slowed(it().speed.x, 4));
    if (const int left = it().limits[0] + edge; left > it().place.x >> 8) {
        it().place.x = left * parts_of_pixel;
        it().speed.x = number(std::abs(it().speed.x));
    }
    if (const int right = it().limits[2] - edge; right < it().place.x >> 8) {
        it().place.x = right * parts_of_pixel;
        it().speed.x = number(-std::abs(it().speed.x));
    }
}

void Item::lie() {
    if (is(PlacedKind::life)) it().step = player().character == 1 ? 1 : 0;
    if (!is_there_already()) return stay_away();
    fall();
    if (is(PlacedKind::points)) jump_back_from_edges();
    if (around_.level().flags.flies) {
        hover();
    } else if (it().charge > 4) {
        if (it().contact.ground) {
            it().place.y -= 8 * parts_of_pixel;
            ++it().path_time;
            it().speed.y = it().fastest_fall = 0x800;
            it().flags.never_falls = true;
        } else if (place().list == ThingPlace::no_list) {
            it().speed.y = number(std::min<int>(it().speed.y, fastest));
            it().fastest_fall = fastest;
            it().flags.never_falls = false;
        }
    } else if (it().speed.y > 0 && !it().contact.ground) {
        ++it().charge;
    }
    grow_old();
}

void Item::give_energy(PlayerState& who) {
    around_.play(it().timer <= 31 ? 106 : it().timer <= 127 ? 107 : 108);
    who.add_health(it().timer);
    who.add_energy(it().count);
    who.sprite.palette = 0;
    flicker(around_, who, around_.data().flicker("energy"), ColourFlicker::Kind::once);
}

void Item::make_invincible(PlayerState& who) {
    around_.play(111);
    who.invincible_time = 660;
    who.safe_time = 0;
    who.nothing_from[ThingState::body_box] = 0x1fdff;
    const LevelState::Mode& mode = around_.level().mode;
    if (!mode.catch_korin && !mode.rock_crushing) set_strike(who, around_, 20, ThingState::body_box, Power::by_setting);
}

void Item::give_charge(PlayerState& who) {
    around_.play(111);
    who.add_energy(PlayerState::cell);
    who.free_charge_time = 900;
    who.free_charge = number(std::min({who.free_charge + PlayerState::cell, 4 * PlayerState::cell, who.cells * PlayerState::cell}));
}

void Item::give_life(PlayerState& who) {
    constexpr std::uint8_t most = 99;
    std::uint8_t& lives = around_.save().lives;
    around_.play(118);
    lives = std::min(static_cast<std::uint8_t>(lives + 1), most);
    who.sprite.palette = 0;
    flicker(around_, who, around_.data().flicker("item"), ColourFlicker::Kind::once);
}

void Item::taken_by(PlayerState& who) {
    it().health = 0;
    RockCrushing* const rocks = around_.rock_crushing();
    switch (static_cast<PlacedKind>(place().kind)) {
        case PlacedKind::invincible: make_invincible(who); break;
        case PlacedKind::charge: give_charge(who); break;
        case PlacedKind::life: give_life(who); break;
        case PlacedKind::points:
            around_.play(100);
            around_.show_won(me(), {}, 10, false);
            if (rocks != nullptr)
                rocks->add_points(100);
            else
                player().points += 10;
            break;
        case PlacedKind::time:
            around_.play(106);
            if (rocks != nullptr) rocks->stop_clock(180);
            break;
        default: give_energy(who); break;
    }
    disappear();
}

bool CharacterFigure::enter() {
    set_up();
    use_looks("collect-item");
    wait_for_player();
    // The colours are those of the character
    const bool has_room = give_picture(9, around_.data().looks("collect-item-sprite").at(it().variant), InOrder{5});
    it().sprite.show(around_.data().looks("collect-item").at(it().variant));
    if (!has_room) return false;
    start(&CharacterFigure::lie, 0);
    it().set_speed(0, 0);
    it().flags.goes_through = it().flags.never_falls = true;
    if (falls_out()) fall_out(-0x200);
    it().timer = 0;
    it().step = it().variant;
    return true;
}

void CharacterFigure::lie() {
    if ((around_.save().progress.items >> it().variant & 1) != 0) return stay_away();
    fall();
    if (around_.level().flags.flies) {
        hover();
    } else if (it().contact.ground) {
        it().place.y -= parts_of_pixel;
        it().speed.y = 0;
        it().flags.never_falls = true;
    }
    grow_old();
}

void CharacterFigure::taken_by(PlayerState&) {
    it().health = 0;
    around_.play(100);
    around_.save().find_character(it().variant);
    give_points(player(), false);
    disappear();
}

bool NewThing::enter() {
    set_up();
    use_looks("unlock-item");
    wait_for_player();
    if (!give_picture(9, {160, 0}, Colours::own)) return false;
    start(&NewThing::lie, 0);
    it().set_speed(0, 0);
    it().flags.goes_through = it().flags.never_falls = true;
    if (falls_out()) {
        it().flags.never_falls = false;
        it().flags.stays_when_far = true;
        it().contact = {};
        it().path_step = 1;
    }
    constexpr std::uint32_t not_for_goku = 0x100;
    if ((place().flags & not_for_goku) != 0 && player().character == 0 && around_.level().mode.story) it().flags.no_hits = it().flags.hidden = true;
    constexpr int pole = 11;
    if (it().variant == pole) it().more().own_30 = true;
    return true;
}

void NewThing::lie() {
    if (is(PlacedKind::more_strength) && player().character != 0) {
        stay_away();
    } else {
        fall();
        if (around_.level().flags.flies) {
            hover();
        } else if (it().contact.ground) {
            it().place.y -= parts_of_pixel;
            it().speed.y = 0;
            it().flags.never_falls = true;
        }
    }
    if (it().flags.stays_when_far && it().place.y >> 8 >= around_.bottom()) it().flags.stays_when_far = false;
}

void NewThing::taken_by(PlayerState&) {
    const LevelState::Flags& now = around_.level().flags;
    if (now.most_stop || now.stop_most || now.everybody_stops) return;
    it().health = 0;
    around_.play(306);
    if (it().more().own_30 && player().character == 0) player().abilities |= PlayerState::can_use_pole;
    constexpr int first_fighter = 24;
    constexpr int last_fighter = 30;
    if (it().variant >= first_fighter && it().variant <= last_fighter) around_.save().find_fighter();
    window_open_ = std::make_shared<bool>(true);
    around_.add(std::make_unique<FoundWindow>(around_, it(), place(), window_open_));
    begin_to_fly();
}

// In the window, from the upper left edge of the screen
constexpr int window_x = 114;
constexpr int window_y = 76;
constexpr int window_edge = 88;

void NewThing::begin_to_fly() {
    start(&NewThing::fly, 0);
    it().speed.x = 0;
    it().flags.belongs_to_scene = it().flags.no_hits = it().flags.goes_through = it().flags.never_falls = true;
    constexpr int up = -0x400;
    constexpr int slower = 56;
    it().speed.y = up;

    // How long it will take
    const Body::Pair camera = around_.camera();
    int y = it().place.y;
    int speed = up;
    int more = 0;
    int steps = 0;
    for (bool was_above = false;; ++steps) {
        speed += more;
        y += speed;
        if (y >> 8 < camera.y + window_edge) more = slower;
        if (y >> 8 < camera.y + window_y) was_above = true;
        if (was_above && y >> 8 > camera.y + window_y) break;
    }
    it().more().own_28 = false;
    if (steps == 0) return;
    const int way = std::abs(((camera.x + window_x) * parts_of_pixel - it().place.x) * parts_of_pixel);
    it().speed.x = number(way / (steps * parts_of_pixel));
    if (it().place.x >> 8 > camera.x + window_x) it().speed.x = number(-it().speed.x);
}

void NewThing::fly() {
    if (!*window_open_) {
        it().flags.hidden = it().flags.goes_next = true;
        return;
    }
    if (it().more().own_29) return;
    if (it().speed.y > 0) {
        it().sprite.flags.priority = 0;
        it().sprite.set_order(2);
    }
    const int y = (it().place.y >> 8) - around_.camera().y;
    if (y < window_edge) it().acceleration.y = 56;
    if (y < window_y) it().more().own_28 = true;
    if (it().more().own_28 && y > window_y) arrive();
}

void NewThing::arrive() {
    const Body::Pair camera = around_.camera();
    it().place = {(camera.x + window_x) * parts_of_pixel, (camera.y + window_y) * parts_of_pixel};
    it().acceleration.y = 0;
    it().set_speed(0, 0);
    if (ThingState* const shine = flash(around_, &me(), {73, 0}); shine != nullptr) {
        shine->sprite.flags.priority = 0;
        shine->sprite.set_order(1);
        shine->sprite.palette = static_cast<std::uint8_t>(shine->sprite.palette + 2);
    }
    around_.play(109);
    it().more().own_29 = true;
    show_what_it_is();
}

void NewThing::show_what_it_is() {
    constexpr int first_new_thing = 5;
    if (!is_upgrade())
        it().step = static_cast<std::uint8_t>(it().variant + first_new_thing);
    else if (it().variant != 0)
        it().step = 4;
    else
        it().step = static_cast<std::uint8_t>(it().step + place().kind - static_cast<int>(PlacedKind::more_health) + 1);
    around_.pictures().load_colours(around_.data().looks("unlock-item").at(it().step), it().sprite.palette & 15);
}

}  // namespace game
