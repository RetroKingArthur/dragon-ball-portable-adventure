#include "Game/Enemies/RedRibbon/IceBlock.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int whole = 10000;
constexpr int broken = 8800;
constexpr int comes_back = 10;  // a step of it
constexpr int wind = 411;
}  // namespace

bool IceBlock::enter() {
    set_up();
    use_looks("ice-block");
    if (!give_picture(16, {158, 0})) return false;
    it().first_hit_step = 0;
    PlacedFlags& more = it().more();
    more.is_heavy = more.cannot_turn = more.keeps_being_hit = more.cannot_be_held = more.is_machine = more.never_dizzy = more.safe_from_ray = true;
    it().flags.stays_when_far = true;
    it().health = whole;
    recover();
    return true;
}

void IceBlock::recover() {
    start(&IceBlock::stand, 0);
    it().set_speed(0, 0);
    it().flags.goes_through = it().flags.is_still = it().flags.never_falls = true;
    if (is_new_one()) it().step = 5;
    for (const int left : {9699, 9399, 9199, 8999})
        if (it().health <= left) ++it().step;
    it().first_hit_step = it().step;
}

void IceBlock::break_up() {
    it().health = broken;
    it().flags.no_hits = it().flags.hidden = true;
    it().timer = it().level == 1 ? 200 : 256;
    it().count = 1;
    for (const bool other_kind : {false, true}) around_.make(std::make_unique<FlyingIce>(around_, &it(), other_kind));
}

void IceBlock::stand() {
    if (it().health < broken) break_up();
    if (it().step == comes_back && it().flags.ended) {
        it().health = whole;
        it().flags.no_hits = false;
        it().more().own_28 = true;
        it().step = 5;
    }
    if (it().timer != 0 && --it().timer == 0) {
        it().flags.hidden = false;
        it().step = comes_back;
        it().count = 0;
    }
    it().first_hit_step = it().step;
}

bool FlyingIce::enter() {
    begin_as_shot();
    const bool has_room = give_picture(4, {130, 24});
    if (other_kind_) me().sprite.variant = 25;
    if (!has_room) return false;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    ThingState::Flags& flags = me().flags;
    flags.goes_through = flags.stays_when_far = flags.never_falls = flags.repeats = flags.no_hits = flags.is_still = true;
    for (Piece& piece : pieces_) send(piece);
    around_.play(wind);
    return true;
}

void FlyingIce::send(Piece& piece) {
    piece.place.x = me().place.x - (chance(64) + 48) * parts_of_pixel;
    piece.place.y = me().place.y + (chance(32) - 16) * parts_of_pixel;
    piece.speed = chance(1024) + 0xf00;
}

void FlyingIce::behave() {
    const int end = me().place.x + 240 * parts_of_pixel;
    if (me().timer != 0 && std::ranges::all_of(pieces_, [&](const Piece& piece) { return piece.place.x > end; })) {
        around_.tools().sound.stop(wind);
        me().flags.gone = true;
        return;
    }
    if (const ThingState* const ice = owner(); ice == nullptr || ice->count == 0) me().timer = 1;
}

void FlyingIce::draw() {
    constexpr int right_edge = 240;
    animate();
    for (Piece& piece : pieces_) {
        piece.place.x += piece.speed;
        show_at(piece.place);
        if (me().timer == 0 && me().sprite.x > right_edge) send(piece);
    }
}

}  // namespace game
