#include "Game/Fight/Fighters/FighterTurn.hpp"

#include "Game/Fight/Pilots/Orders.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int full_guard = 16;
constexpr int usual_order = 6;
constexpr int behind = 7;
constexpr int usual_priority = 2;
constexpr int guards_variant = 42;

}  // namespace

FighterTurn::FighterTurn(const ScreenTools& tools, FighterMoves& moves, Fighter& me) : tools_(tools), moves_(moves), me_(me), series_end_(moves) {}

void FighterTurn::place(Fighter& me, int side, const FightSetup::Contestant& one, const FighterSheets& sheets) {
    constexpr int first_x = 196 * 256;
    constexpr int distance = 120 * 256;
    constexpr std::uint32_t room = 0x1000;  // for tiles
    me = {};
    me.side = side;
    me.character = one.character;
    me.colours = one.look;
    me.health = one.health;
    me.energy = one.energy;
    me.energy_cells = one.energy_cells;
    me.guard = full_guard;
    me.x = first_x + side * distance;
    me.y = FighterMoves::floor_y;
    for (engine::SpriteBox& box : me.boxes) box.kind = 0;
    me.speeds = &sheets.common[FighterSheets::still];
    me.sprite.place = engine::SpriteList::sprite_tiles + static_cast<std::uint32_t>(side) * room;
    me.sprite.order = usual_order;
    me.sprite.priority = usual_priority;
    me.sprite.palette = side;
}

// First only the colours, from a picture that brings them, then only the tiles of the pose
void FighterTurn::begin() {
    constexpr int first_colours = 46;
    constexpr int first_pose = 44;
    moves_.show(me_, me_.colours + first_colours);
    me_.sprite.running.variant = 0xff;
    me_.sprite.keeps_tiles = true;
    moves_.animate(me_);
    me_.state = act::wait;
    me_.sprite.keeps_tiles = false;
    me_.sprite.keeps_colours = true;
    me_.show(first_pose);
    moves_.animate(me_);
}

bool FighterTurn::step(const Input&) {
    switch (mode_) {
        case Mode::waits:
            me_.orders = 0;
            moves_.step(me_);
            break;
        case Mode::fights: step_fight(); break;
        case Mode::stands_still: step_stand_still(); break;
        case Mode::has_won: step_won(); break;
        case Mode::has_lost: step_lost(); break;
        case Mode::is_beaten: series_end_.step_beaten(me_); break;
        case Mode::comes_back: series_end_.step_return(me_); break;
    }
    return true;
}

void FighterTurn::pose(FightCast::Pose pose) {
    constexpr int first = 44;
    me_.state = act::pose;
    moves_.show(me_, first + static_cast<int>(pose));
    me_.counter = 0;
    me_.is_busy = true;
}

void FighterTurn::fight() {
    mode_ = Mode::fights;
    for (std::size_t i = 0; i < colours_.size(); ++i) colours_[i] = tools_.palettes.sprite_colour(me_.side * 16 + static_cast<int>(i));
}

void FighterTurn::stand_still() {
    if (me_.has(FighterMoves::struck | found::blow_was_weaker)) me_.sprite.order = behind;
    mode_ = Mode::stands_still;
}

void FighterTurn::go_on() { mode_ = !me_.is_over ? Mode::fights : me_.health > 0 ? Mode::has_won : Mode::has_lost; }

void FighterTurn::win() {
    mode_ = Mode::has_won;
    me_.is_over = me_.is_busy = true;
}

void FighterTurn::lose() {
    mode_ = Mode::has_lost;
    const bool falls_already = me_.has(box::throws_down) || (me_.has(box::throws_from_above) && me_.in_air) || (me_.has(box::cannot_be_parried) && !me_.in_air);
    if (!falls_already) moves_.start(me_, act::be_beaten);
    me_.is_over = me_.is_busy = true;
}

void FighterTurn::end_series(bool stays_down) {
    mode_ = stays_down ? Mode::is_beaten : Mode::comes_back;
    restore_colours();
    me_.state = 0;
    me_.is_busy = true;
}

void FighterTurn::begin_step() {
    me_.sprite.kind = engine::Sprite::Kind::normal;
    me_.sprite.speed = static_cast<std::uint8_t>(16 >> moves_.moment().slowness);
}

void FighterTurn::step_fight() {
    constexpr int for_a_hit = 32;
    constexpr int for_a_hit_with_beams = 8;
    const int most_energy = me_.energy_cells * FighterMoves::one_level;
    const int before = me_.energy;
    const bool fires = me_.state == act::fire_wave || me_.state == act::do_great_attack;
    if (me_.has(found::has_hit | found::blow_is_over) && me_.energy <= most_energy) me_.energy += fires ? for_a_hit_with_beams : for_a_hit;
    me_.weight = 0;
    me_.moves_by_itself = me_.has_no_body = me_.moves_when_still = false;
    if (me_.wants(order::jump_after_up)) me_.orders = (me_.orders & ~order::jump_after_up) | order::jump;
    begin_step();
    me_.sprite.order = usual_order;
    me_.sprite.priority = usual_priority;
    me_.attacks = me_.blow_goes_through = false;
    moves_.step(me_);

    step_move();
    hit_with_move();
    if (me_.row_left > 0 && --me_.row_left == 0) FighterMoves::clear_row(me_);
    me_.energy = std::min(me_.energy, most_energy);
    if (before < me_.energy && before >> 8 != me_.energy >> 8) moves_.bars().flash(me_.side);
    step_guard();
    step_charge();
    const bool is_thrown_about = (me_.state >= act::be_struck && me_.state <= act::hit_wall) || me_.state == act::be_dashed_down;
    if (!is_thrown_about) moves_.moment().hits[static_cast<std::size_t>(1 - me_.side)] = 0;
}

// The frames of the move go with the picture
void FighterTurn::step_move() {
    const int passed = me_.sprite.speed << 4;
    const auto begin_frame = [&] {
        me_.frame_left = me_.move()->time * 256 - passed;
        me_.power = me_.move()->power;
    };
    if (me_.shown != me_.sprite.animation) {
        me_.shown = me_.sprite.animation;
        const FighterSheet& sheet = moves_.sheet(me_);
        me_.moves = me_.shown.number == sheet.normal ? &sheet.moves : &sheet.special_moves;
        me_.frame = me_.moves->first.at(me_.shown.variant);
        return begin_frame();
    }
    if (me_.has(found::blow_goes_on)) return;
    if (me_.frame_left > 0) {
        me_.frame_left -= passed;
        return;
    }
    me_.frame = static_cast<std::size_t>(static_cast<int>(me_.frame) + me_.move()->next);
    begin_frame();
    constexpr int swing_ahead = 19;
    constexpr int swing_up = 20;
    const FighterShape& blow = me_.move()->blow;
    const std::uint32_t meaning = me_.move()->meaning;
    const int y = (me_.y >> 8) + ((blow.top + blow.bottom) >> 1);
    const int end = (me_.x >> 8) + (blow.right - 10) * me_.direction();
    if ((meaning & box::throws_down) != 0) moves_.effect(swing_ahead, me_, FighterMoves::Turned::against_him, end, y);
    if ((meaning & box::throws_up) != 0) moves_.effect(swing_up, me_, FighterMoves::Turned::as_he, (me_.x >> 8) + ((blow.right + blow.left) >> 1) * me_.direction(), y);
    if ((meaning & box::throws_from_above) != 0) moves_.effect(swing_up, me_, FighterMoves::Turned::as_he_upside_down, end, y);
}

void FighterTurn::hit_with_move() {
    if (!me_.attacks) return;
    const MoveFrame& move = *me_.move();
    moves_.boxes().add_to(me_, move.blow, move.meaning | (me_.blow_goes_through ? box::beam : 0), move.power);
}

void FighterTurn::step_guard() {
    constexpr int comes_back_in = 8;
    constexpr int slowly = 320;
    const int state = me_.state;
    const bool cannot = (state >= act::guard && state <= act::drop_from_wall) || (state >= act::strike && state <= act::end_blow_in_air) || state == act::jump_again || state == act::be_held ||
                        state == act::be_drained;
    if (cannot) {
        if (me_.guard_wait > 0) --me_.guard_wait;
    } else if (state == act::come_to) {
        me_.guard_wait = 0;
        me_.guard = full_guard;
    } else if (me_.guard_wait > 0) {
        if (--me_.guard_wait == 0) me_.guard_wait = -comes_back_in;
    } else if (me_.guard_wait < 0) {
        me_.guard += 2;
        if (++me_.guard_wait == 0 || me_.guard >= full_guard) me_.guard_wait = 0;
    } else if (me_.guard < full_guard) {
        me_.guard_time += 16 >> moves_.moment().slowness;
        if (me_.guard_time > slowly) {
            ++me_.guard;
            me_.guard_time = 0;
        }
    }
}

void FighterTurn::step_charge() {
    const int state = me_.state;
    const bool is_out_of_control = (state >= act::be_struck && state <= act::come_to) || state == act::fire_wave || state == act::do_great_attack || state == act::be_gripped ||
                                   state == act::be_dashed_down || (state >= act::be_held && state <= act::be_caught);
    if (!is_out_of_control && moves_.sheet(me_).charges && me_.wants(order::charge) && me_.energy >= FighterMoves::one_level) return load_charge();
    // After vanishing he can still let go
    if (is_out_of_control || state != act::vanish || (me_.remembered & order::let_go) == 0) me_.charge = 0;
    me_.orders &= ~order::charge;
    restore_colours();
}

void FighterTurn::load_charge() {
    constexpr int in_a_step = 8;
    const int most = me_.energy >> 8;
    const int level = me_.charge >> 8;
    const int steps = moves_.moment().steps;
    me_.charge += in_a_step;
    show_colours((static_cast<std::int16_t>(steps) >> 1) & 3);
    if (me_.charge >= most << 8) {
        me_.charge = most << 8;
        me_.flash ^= 4;
    } else {
        me_.flash = level < me_.charge >> 8 ? 2 : 0;
    }
    if (steps % 16 == 0) moves_.sound(moves_.sheet(me_).charge.sounds.at(static_cast<std::size_t>(level)));
}

// More red, less of the others, in four steps
void FighterTurn::show_colours(int step) const {
    std::array<engine::Colour, 16> shown{};
    const auto part = [](engine::Colour colour, int shift, int more) { return std::clamp((colour >> shift & 31) + more, 0, 31) << shift; };
    std::ranges::transform(colours_, shown.begin(), [&](engine::Colour colour) {
        const int others = (step - 2) * 4;
        return static_cast<engine::Colour>(part(colour, 0, step * 4) | part(colour, 5, others) | part(colour, 10, others));
    });
    tools_.palettes.load_sprites(shown, me_.side * 16);
}

// One of them tells whether they are changed
void FighterTurn::restore_colours() const {
    constexpr int sample = 4;
    if (colours_[sample] != tools_.palettes.sprite_colour(me_.side * 16 + sample)) tools_.palettes.load_sprites(colours_, me_.side * 16);
}

void FighterTurn::step_stand_still() {
    me_.attacks = me_.blow_goes_through = false;
    if (me_.wants(order::strike | order::let_go | order::begin_charge)) me_.remembered |= me_.orders;
    begin_step();
    if (me_.has(found::guard_was_hit) || me_.moves_when_still) {
        me_.moves_when_still = false;
        moves_.step(me_);
    } else if (me_.has(found::guards) && me_.state == act::walk_back) {
        moves_.show(me_, guards_variant);
        moves_.animate(me_);
    }
    me_.screen_x = me_.x >> 8;
    me_.screen_y = me_.y >> 8;
    restore_colours();
}

void FighterTurn::step_won() {
    constexpr int goku = 0;
    me_.orders = me_.found = 0;
    me_.weight = 0;
    me_.moves_by_itself = false;
    begin_step();
    if (me_.state == act::hover) me_.orders = order::jump;
    if (me_.state == act::do_great_attack && me_.character == goku) me_.counter = 0;
    moves_.step(me_);
    me_.screen_x = me_.x >> 8;
    me_.screen_y = me_.y >> 8;
    const int state = me_.state;
    const bool goes_on = state == act::do_great_attack || state == act::be_gripped || state == act::be_dashed_down || state == act::be_held || state == act::be_drained;
    if (state == act::hover || (!goes_on && me_.in_air && me_.change_y <= 0)) moves_.start(me_, act::fall);
    restore_colours();
    if (me_.state == act::stand && moves_.moment().slowness == 0) me_.is_busy = false;
}

void FighterTurn::step_lost() {
    me_.orders = 0;
    me_.weight = 0;
    me_.moves_by_itself = false;
    begin_step();
    if (me_.state == act::hover) me_.orders = order::jump;
    moves_.step(me_);
    me_.screen_x = me_.x >> 8;
    me_.screen_y = me_.y >> 8;
    restore_colours();
    if (me_.state == act::come_to) me_.state = act::lie_beaten;
    if (me_.state == act::lie_beaten) me_.is_busy = false;
}

bool FighterFigure::step(const Input&) {
    const FightCamera::Place view = moves_.camera().place();
    if (me_.shake_left > 0) --me_.shake_left;
    const Shakes::Jump jump = data_.shakes.jump(me_.shake, me_.shake_left);
    me_.screen_x = (me_.x >> 8) - view.x + jump.x;
    me_.screen_y = (me_.y >> 8) - view.y + jump.y;
    me_.sprite.x = static_cast<std::int16_t>(me_.screen_x);
    me_.sprite.y = static_cast<std::int16_t>(me_.screen_y);
    tools_.sprites.show(me_.sprite);
    return true;
}

}  // namespace game
