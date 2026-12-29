#include "Game/Fight/Rules/FightBoxes.hpp"

namespace game {
namespace {

constexpr std::uint32_t beam_or_half = box::beam | box::half_for_guard;
constexpr std::uint32_t throws = box::throws_down | box::throws_up | box::throws_from_above;

constexpr bool has(const FightBox& one, std::uint32_t meaning) { return (one.meaning & meaning) != 0; }
constexpr bool cross(int first, int last, int other_first, int other_last) {
    return (first >= other_first && first <= other_last) || (other_first >= first && other_first <= last);
}

namespace sound {
constexpr int hit = 204;
constexpr int guard_breaks = 205;
constexpr int hard_hit = 206;
constexpr int guarded = 211;
constexpr int blows_meet = 213;
constexpr int parried = 214;
}  // namespace sound

namespace effect {
constexpr int hit = 1;
constexpr int own_guard = 2;
constexpr int guarded = 3;
constexpr int caught = 4;
constexpr int blows_meet = 15;
constexpr int thrown_down = 16;
constexpr int thrown_up = 17;
constexpr int parried = 18;
}  // namespace effect

}  // namespace

bool FightBox::meets(const FightBox& other) const { return cross(left, right, other.left, other.right) && cross(top, bottom, other.top, other.bottom); }

void FightBoxes::add(int side, const FightBox& box) {
    constexpr std::size_t most = 9;
    Boxes& boxes = boxes_[static_cast<std::size_t>(side)];
    if (box.meaning == 0 || box.top == box.bottom || box.left == box.right || boxes.size() == most) return;
    boxes.push_back(box);
}

namespace {

FighterShape body_of_move(const Fighter& fighter) {
    const MoveFrame* const move = fighter.move();
    return move == nullptr ? FighterShape{} : move->body;
}

FightEffects::Look look_of(const Fighter& fighter, bool upside_down = false) {
    return {.see_through = fighter.sprite.kind == engine::Sprite::Kind::see_through, .mirrored = fighter.sprite.mirrored, .upside_down = upside_down || fighter.sprite.upside_down};
}

}  // namespace

FightBox FightBoxes::around(const Fighter& fighter, const FighterShape& shape) {
    const int x = fighter.x >> 8;
    const int y = fighter.y >> 8;
    if (fighter.looks_right) return {.left = x + shape.left, .top = y + shape.top, .right = x + shape.right, .bottom = y + shape.bottom};
    return {.left = x - shape.right, .top = y + shape.top, .right = x - shape.left, .bottom = y + shape.bottom};
}

void FightBoxes::add_to(const Fighter& fighter, const FighterShape& shape, std::uint32_t meaning, int counter) {
    FightBox box = around(fighter, shape);
    box.meaning = meaning;
    box.counter = counter;
    add(fighter.side, box);
}

void FightBoxes::clear() {
    for (Boxes& boxes : boxes_) boxes.clear();
}

bool FightBoxes::step(const Input&) {
    if (stands_still_) return true;
    for (Fighter& fighter : two_) fighter.found = 0;
    if (!hits_are_off_) check();
    return true;
}

void FightBoxes::check() {
    // They take turns in being first
    const auto first = static_cast<std::size_t>(moment_.steps & 1);
    Fighter& a = two_[first];
    Fighter& b = two_[1 - first];
    // Where an effect comes that nobody has given a place: far above the picture
    constexpr FightCamera::Place nowhere{0, -0x65c0};
    centre_ = nowhere;
    for (const FightBox& mine : boxes_[first]) {
        for (const FightBox& other : boxes_[1 - first]) {
            centre_ = {static_cast<std::int16_t>(mine.left + mine.right + other.left + other.right) >> 2,
                       static_cast<std::int16_t>(mine.top + mine.bottom + other.top + other.bottom) >> 2};
            if (!mine.meets(other)) continue;
            const Next next = meet(a, mine, b, other);
            if (next == Next::nothing) return;
            if (next == Next::first_box) break;
        }
    }
    const auto body_of = [](const Fighter& fighter) { return fighter.has_no_body ? FightBox{} : around(fighter, body_of_move(fighter)); };
    const FightBox body = body_of(a);
    const FightBox other_body = body_of(b);
    if (strike(b, boxes_[1 - first], a, body)) return;
    strike(a, boxes_[first], b, other_body);
}

void FightBoxes::show(int kind, const Fighter& look) {
    effects_->add(kind, look_of(look), centre_);
}

void FightBoxes::shake(Fighter& fighter, int kind, int steps) {
    fighter.shake = kind;
    fighter.shake_left = steps;
}

FightBoxes::Next FightBoxes::meet(Fighter& a, const FightBox& mine, Fighter& b, const FightBox& other) {
    if (has(mine, box::beam) && has(other, box::beam)) return Next::first_box;
    if (grips(a, mine, b, other)) return Next::nothing;
    // Nobody can stop a beam with a blow
    if (has(mine, box::beam))
        b.power = 0;
    else if (has(other, box::beam))
        a.power = 0;

    if (has(mine, box::parry)) {
        if (has(other, box::parry)) return Next::nothing;
        if (has(other, box::blow)) {
            parry(a, b, other);
            return Next::nothing;
        }
    }
    if (has(other, box::parry) && has(mine, box::blow)) {
        parry(b, a, mine);
        return Next::nothing;
    }
    if (has(mine, box::reach)) {
        if (has(other, box::reach)) {
            a.found |= found::both_reach;
            b.found |= found::both_reach;
            return Next::nothing;
        }
        if (has(other, box::blow)) {
            b.found |= found::blow_goes_on;
            a.found |= found::meets_blow;
            return Next::nothing;
        }
    }
    if (has(mine, box::blow) && has(other, box::reach)) {
        a.found |= found::blow_goes_on;
        b.found |= found::meets_blow;
        return Next::nothing;
    }
    if (has(mine, box::guard) && has(other, box::blow)) {
        guard(a, b, other, true);
        return Next::nothing;
    }
    if (has(other, box::guard) && has(mine, box::blow)) {
        guard(b, a, mine, true);
        return Next::nothing;
    }
    if ((has(mine, box::guard) && has(other, box::reach)) || (has(other, box::guard) && has(mine, box::reach))) return Next::box;
    if (has(mine, box::parry) && has(other, box::reach)) {
        a.found |= found::blow_goes_on;
        return Next::nothing;
    }
    if (has(other, box::parry) && has(mine, box::reach)) {
        b.found |= found::blow_goes_on;
        return Next::nothing;
    }
    if ((has(mine, box::guard) && has(other, box::parry)) || (has(other, box::guard) && has(mine, box::parry))) return Next::box;
    compare(a, mine, b);
    return Next::nothing;
}

bool FightBoxes::grips(Fighter& a, const FightBox& mine, Fighter& b, const FightBox& other) {
    for (const std::uint32_t kind : {box::first_grip, box::second_grip, box::third_grip}) {
        if (has(mine, kind) && !has(other, box::beam)) {
            grip(a, b, kind);
            return true;
        }
        if (has(other, kind) && !has(mine, box::beam)) {
            grip(b, a, kind);
            return true;
        }
    }
    return false;
}

void FightBoxes::grip(Fighter& who, Fighter& whom, std::uint32_t kind) {
    whom.found |= kind == box::first_grip    ? found::is_caught | found::is_hit
                  : kind == box::second_grip ? found::is_caught_second | found::is_hit
                                             : found::is_caught_third;
    who.found |= found::has_hit;
    show(effect::caught, who);
    if (kind == box::first_grip) ++hits_of(who);
}

void FightBoxes::parry(Fighter& who, Fighter& striker, const FightBox& blow) {
    if (has(blow, box::cannot_be_parried)) {
        break_guard(who, striker);
        return;
    }
    constexpr int pause = 22;
    tools_.sound.start_effect(sound::parried);
    who.found |= found::blow_is_over;
    who.remembered = 0;
    striker.found |= found::blow_was_weaker;
    show(effect::parried, striker);
    striker.power = 0;
    moment_.pause = pause;
    tools_.stage.start(std::make_unique<FighterFlash>(tools_, data_, sight_, who.side));
}

void FightBoxes::guard(Fighter& who, Fighter& striker, const FightBox& blow, bool with_box) {
    who.counter = blow.counter;
    who.guard -= striker.power >> (has(blow, beam_or_half) ? 2 : 1);
    if (who.guard <= 0) {
        break_guard(who, striker);
        return;
    }
    constexpr int pause = 7;
    striker.power = 0;
    striker.found |= found::blow_is_over;
    who.found |= found::guards;
    if (!has(blow, box::beam))
        moment_.pause = pause;
    else if (with_box)
        who.found |= found::guards_beam;
    tools_.sound.start_effect(sound::guarded);
    show(effect::guarded, who);
    shake(who, 1, 10);
}

// The stronger blow goes on with what is left of it
void FightBoxes::compare(Fighter& a, const FightBox& mine, Fighter& b) {
    const int more = a.power - b.power;
    tools_.sound.start_effect(sound::blows_meet);
    if (more == 0) {
        constexpr int pause = 15;
        a.found |= found::blow_is_over;
        b.found |= found::blow_is_over;
        show(effect::blows_meet, a);
        a.power = b.power = 0;
        moment_.pause = pause;
        return;
    }
    constexpr int pause = 5;
    Fighter& stronger = more > 0 ? a : b;
    Fighter& weaker = more > 0 ? b : a;
    stronger.power = more > 0 ? more : -more;
    weaker.power = 0;
    stronger.found |= found::blow_goes_on;
    weaker.found |= found::blow_was_weaker;
    show(effect::blows_meet, weaker);
    if (!has(mine, box::beam)) moment_.pause = pause;
}

bool FightBoxes::strike(Fighter& who, const Boxes& boxes, Fighter& whom, const FightBox& body) {
    if (body.left == body.right) return false;
    for (const FightBox& one : boxes) {
        if (!one.meets(body)) continue;
        if (has(one, box::blow)) {
            hit(who, one, whom);
            return true;
        }
        if (has(one, box::reach)) whom.found |= found::is_near;
    }
    return false;
}

void FightBoxes::hit(Fighter& who, const FightBox& blow, Fighter& whom) {
    const FightBox body = around(whom, body_of_move(whom));
    const FightCamera::Place where_they_meet{static_cast<std::int16_t>(body.left + body.right + blow.left + blow.right) >> 2,
                                             static_cast<std::int16_t>(body.top + body.bottom + blow.top + blow.bottom) >> 2};
    centre_ = where_they_meet;
    for (const std::uint32_t kind : {box::first_grip, box::second_grip, box::third_grip})
        if (has(blow, kind)) {
            grip(who, whom, kind);
            return;
        }
    if (whom.state == act::walk_back && whom.guard > 0) {
        guard(whom, who, blow, false);
        return;
    }
    if (whom.guard > 0) {
        whom.guard -= has(blow, box::half_for_guard) ? who.power >> 1 : who.power;
        if (whom.guard <= 0) {
            break_guard(whom, who);
            return;
        }
        constexpr int pause = 12;
        who.power = 0;
        whom.found |= found::guard_was_hit;
        who.found |= found::blow_is_over;
        show(effect::own_guard, whom);
        tools_.sound.start_effect(sound::blows_meet);
        if (!has(blow, box::beam)) moment_.pause = pause;
        shake(whom, 3, 10);
        return;
    }
    whom.health -= who.power;
    who.power = 0;
    whom.found |= found::is_hit | (blow.meaning & found::ways_to_fall);
    who.found |= found::has_hit;
    ++hits_of(who);
    if (has(blow, box::throws_down)) {
        show(effect::thrown_down, who);
    } else if (has(blow, box::throws_up)) {
        show(effect::thrown_up, who);
    } else if (has(blow, box::throws_from_above)) {
        effects_->add(effect::thrown_up, look_of(who, true), centre_);
    } else {
        show(effect::hit, who);
    }
    constexpr int hard_pause = 5;
    constexpr int beam_pause = 2;
    constexpr int pause = 10;
    tools_.sound.start_effect(has(blow, throws) ? sound::hard_hit : sound::hit);
    moment_.pause = has(blow, throws) ? hard_pause : has(blow, box::beam) ? beam_pause : pause;
    shake(whom, 0, 10);
}

void FightBoxes::break_guard(Fighter& whom, Fighter& striker) {
    constexpr int pause = 35;
    constexpr int strong = 2;
    whom.health -= striker.power;
    striker.power = 0;
    striker.remembered = 0;
    whom.guard = 0;
    whom.found |= found::is_hit;
    striker.found |= found::breaks_guard;
    moment_.pause = pause;
    camera_->shake(strong);
    shake(whom, strong, 13);
    show(effect::caught, striker);
    moment_.flashes_white = true;
    ++hits_of(striker);
    if (const int cry = data_.fighter(whom.character).hurt_voice; cry != 0) tools_.sound.start_effect(cry);
    tools_.sound.start_effect(sound::guard_breaks);
}

}  // namespace game
